#!/usr/bin/env python3
"""Read-only module migration policy and immutable-manifest verification.

Checks the module SQL corpus (`data/sql/world`, `data/sql/character`; direct
`*.sql` children only) against the immutable baseline manifest
(`data/vmangos/manifest.json`) and the port profile (`data/vmangos/baseline.json`).
It never executes SQL, never reads or touches archive/donor trees and never
claims that a manifest proves historical immutability or database application.
"""

import argparse
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROFILE = ROOT / "data" / "vmangos" / "baseline.json"
MANIFEST = ROOT / "data" / "vmangos" / "manifest.json"
NAME_RE = {"world": re.compile(r"^(\d{14})_world\.sql$"), "character": re.compile(r"^(\d{14})_char\.sql$")}
DIRS = {"world": "world", "character": "character"}
# The active VMaNGOS module scanner does not understand line-start DELIMITER
# directives or conditional comments (it treats `/*! ... */` as plain text).
FORBIDDEN = [
    ("DELIMITER directive", re.compile(r"(?im)^\s*DELIMITER\b")),
    ("version-comment statement", re.compile(r"/\*!")),
]


def file_digest(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def migration_digest(files):
    digest = hashlib.sha256()
    for path in files:
        digest.update(path.name.encode("utf-8"))
        digest.update(b"\0")
        # Git may normalize line endings when the donor is checked out on Windows.
        digest.update(path.read_text(encoding="utf-8").encode("utf-8"))
        digest.update(b"\0")
    return digest.hexdigest()


def migration_files(root, database):
    return sorted((root / "data" / "sql" / database).glob("*.sql"))


def repository_files(root):
    """Current direct-child module SQL files keyed by relative posix path."""
    found = {}
    for database in ("world", "character"):
        directory = root / "data" / "sql" / DIRS[database]
        if not directory.is_dir():
            continue
        for path in sorted(directory.iterdir()):
            if path.is_file() and path.suffix == ".sql":
                found[path.relative_to(root).as_posix()] = path
    return found


def check_host_tokens(core, contract=None):
    """Read-only check of active VMaNGOS host token contract (shared with preflight)."""
    from prepare_vmangos_migrations import CONTRACT

    items = contract if contract is not None else CONTRACT
    errors = []
    for name, tokens in items.items():
        path = Path(core) / name
        if not path.is_file():
            errors.append(f"VMaNGOS host file missing: {name}")
            continue
        source = path.read_text(encoding="utf-8", errors="replace")
        for token in tokens:
            if token not in source:
                errors.append(f"VMaNGOS host contract missing {token} in {name}")
    return errors


def core_revision_info(core, profile):
    info = {"head": None, "dirty": None, "baseline": profile.get("target_core_baseline"), "matches": None}
    if not core:
        return info
    core = Path(core)
    try:
        head = subprocess.run(["git", "-C", str(core), "rev-parse", "HEAD"], capture_output=True, text=True, timeout=15)
        if head.returncode == 0:
            info["head"] = head.stdout.strip()
            info["matches"] = info["head"] == info["baseline"]
        status = subprocess.run(["git", "-C", str(core), "status", "--porcelain"], capture_output=True, text=True, timeout=15)
        if status.returncode == 0:
            info["dirty"] = bool(status.stdout.strip())
    except (OSError, subprocess.SubprocessError):
        pass
    return info


def check(root=None, core=None, manifest_path=None, profile_path=None, allow_drafts=False):
    """Return (errors, report). Pure read-only; never raises on policy violations."""
    root = Path(root) if root is not None else ROOT
    manifest_path = Path(manifest_path) if manifest_path is not None else (root / "data" / "vmangos" / "manifest.json")
    profile_path = Path(profile_path) if profile_path is not None else (root / "data" / "vmangos" / "baseline.json")
    errors = []
    report = {
        "manifest_entries": 0,
        "baseline_files": 0,
        "added": [],
        "added_drafts": [],
        "changed": [],
        "removed": [],
        "renamed": [],
        "duplicate_ids": [],
        "cross_stream_overlap": [],
        "forbidden": [],
        "invalid_names": [],
        "skip_mismatch": [],
        "core_revision": {},
        "manifest_limit": "Manifest proves only that files match the snapshot; it does not prove historical immutability or database application.",
    }
    try:
        profile = json.loads(Path(profile_path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        return [f"cannot read baseline profile: {exc}"], report
    try:
        manifest = json.loads(Path(manifest_path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        return [f"cannot read baseline manifest: {exc}"], report

    entries = manifest.get("files")
    if not isinstance(entries, list) or not entries:
        return ["baseline manifest has no files list"], report
    report["manifest_entries"] = len(entries)
    by_path = {}
    by_id_stream = {}
    for entry in entries:
        if not isinstance(entry, dict):
            errors.append("manifest entry is not an object")
            continue
        rel = entry.get("path", "")
        database = entry.get("database")
        if database not in NAME_RE:
            errors.append(f"manifest entry has invalid database: {rel}")
            continue
        match = NAME_RE[database].match(Path(rel).name)
        if not match or match.group(1) != entry.get("id"):
            errors.append(f"manifest entry has invalid source identity: {rel}")
            continue
        if rel in by_path:
            errors.append(f"duplicate manifest path: {rel}")
        by_path[rel] = entry
        stream_id = (database, entry["id"])
        if stream_id in by_id_stream:
            errors.append(f"duplicate manifest ID in {database}: {entry['id']}")
        by_id_stream[stream_id] = rel
        size = Path(root / rel).stat().st_size if (Path(root) / rel).is_file() else None
        if size is not None and entry.get("size") not in (None, size):
            errors.append(f"manifest size mismatch for {rel}: recorded {entry.get('size')} current {size}")

    # The immutable manifest must be internally consistent with the baseline
    # profile digests and skip map.
    for database, recorded in profile.get("migration_sha256", {}).items():
        immutable_rel = sorted(rel for rel in by_path if by_path[rel].get("database") == database)
        manifest_files = [Path(root) / rel for rel in immutable_rel if (Path(root) / rel).is_file()]
        if [p.relative_to(root).as_posix() for p in manifest_files] != immutable_rel:
            errors.append(f"manifest {database} file set does not match its recorded paths")
        elif migration_digest(manifest_files) != recorded:
            errors.append(f"manifest {database} digest differs from baseline profile")
    recorded_skip = profile.get("skip_character_migrations", {})
    manifest_skip = {
        Path(rel).name: entry.get("reason")
        for rel, entry in by_path.items()
        if entry.get("database") == "character" and entry.get("status") == "skipped"
    }
    if manifest_skip != recorded_skip:
        errors.append("manifest skip map differs from baseline profile skip_character_migrations")
        report["skip_mismatch"] = [sorted(set(manifest_skip.items()) ^ set(recorded_skip.items()))]

    # Snapshot fingerprint.
    snapshot = profile.get("snapshot", {})
    if core is not None and snapshot.get("path"):
        snap = Path(core) / snapshot["path"]
        if not snap.is_file():
            errors.append(f"snapshot missing in core checkout: {snapshot['path']}")
        elif file_digest(snap) != snapshot.get("sha256"):
            errors.append("world snapshot fingerprint changed")
    report["core_revision"] = core_revision_info(core, profile)
    if core is not None:
        errors.extend(check_host_tokens(core))

    # Current files vs manifest.
    current = repository_files(root)
    report["baseline_files"] = len(by_path)
    seen_ids = {}
    for rel, path in sorted(current.items()):
        database = "world" if "/world/" in f"/{rel}" else "character"
        match = NAME_RE[database].match(path.name)
        if not match:
            report["invalid_names"].append(rel)
            continue
        ident = match.group(1)
        seen_ids.setdefault((database, ident), []).append(rel)
        if database == "character" and not path.name.endswith("_char.sql"):
            report["invalid_names"].append(rel)
        if rel in by_path:
            if by_path[rel].get("sha256") != file_digest(path):
                report["changed"].append(rel)
            continue
        # Not in manifest: try to detect a rename of an immutable entry by
        # matching an immutable entry's ID in the same stream.
        if (database, ident) in by_id_stream and by_id_stream[(database, ident)] not in current:
            report["renamed"].append({"from": by_id_stream[(database, ident)], "to": rel})
        else:
            report["added"].append(rel)
        text = path.read_text(encoding="utf-8", errors="replace")
        for label, pattern in FORBIDDEN:
            if pattern.search(text):
                report["forbidden"].append(f"{rel}: {label}")
    for rel in sorted(by_path):
        if rel not in current:
            if not any(r.get("from") == rel for r in report["renamed"]):
                report["removed"].append(rel)
    # Heuristic for a renamed immutable file that kept the naming convention:
    # one immutable entry removed and one new-ID file added in the same stream.
    if len(report["removed"]) == 1 and len(report["added"]) == 1:
        removed_rel = report["removed"][0]
        added_rel = report["added"][0]
        removed_stream = "world" if "/world/" in f"/{removed_rel}" else "character"
        added_stream = "world" if "/world/" in f"/{added_rel}" else "character"
        if removed_stream == added_stream:
            report["renamed"].append({"from": removed_rel, "to": added_rel})
            report["removed"].remove(removed_rel)
            report["added"].remove(added_rel)
    for (database, ident), rels in sorted(seen_ids.items()):
        if len(rels) > 1:
            report["duplicate_ids"].append({"database": database, "id": ident, "paths": rels})
    world_ids = {ident for (database, ident) in seen_ids if database == "world"}
    char_ids = {ident for (database, ident) in seen_ids if database == "character"}
    report["cross_stream_overlap"] = sorted(world_ids & char_ids)

    if report["changed"]:
        errors.append(f"immutable migration content changed: {report['changed']}")
    if report["removed"]:
        errors.append(f"immutable migration removed: {report['removed']}")
    if report["renamed"]:
        errors.append(f"immutable migration renamed: {report['renamed']}")
    if report["forbidden"]:
        errors.extend(f"forbidden module SQL construct: {item}" for item in report["forbidden"])
    if report["invalid_names"]:
        errors.extend(f"invalid module migration filename: {item}" for item in report["invalid_names"])
    if report["duplicate_ids"]:
        errors.extend(f"duplicate migration ID in stream: {item}" for item in report["duplicate_ids"])
    if report["added"]:
        if allow_drafts:
            report["added_drafts"] = list(report["added"])
            # Validate IDs against current files of both streams? Cross-stream
            # overlap is allowed by per-database ledgers and reported only.
            for rel in report["added"]:
                database = "world" if "/world/" in f"/{rel}" else "character"
                ident = NAME_RE[database].match(Path(rel).name).group(1)
                if (database, ident) in by_id_stream:
                    errors.append(f"added migration ID collides with immutable {database} entry: {rel}")
        else:
            errors.append(
                "unpublished draft migration(s) require explicit review/approval (pass --allow-drafts to report as drafts, never as applied): "
                + ", ".join(report["added"])
            )
    elif allow_drafts:
        # report added drafts even if empty
        pass
    return errors, report


def format_report(report, errors, allow_drafts=False):
    lines = [
        f"Baseline manifest entries: {report['manifest_entries']}",
        f"Added: {len(report['added'])}; changed: {len(report['changed'])}; removed: {len(report['removed'])}; renamed: {len(report['renamed'])}",
        f"Duplicate IDs: {len(report['duplicate_ids'])}; cross-stream overlap (allowed by per-database ledgers): {len(report['cross_stream_overlap'])}",
    ]
    if report["cross_stream_overlap"]:
        lines.append("  overlap IDs: " + ", ".join(report["cross_stream_overlap"]))
    if allow_drafts and report["added"]:
        lines.append("Added drafts (not applied, not verified in any realm): " + ", ".join(report["added"]))
    cr = report.get("core_revision") or {}
    if cr.get("head"):
        state = "dirty" if cr.get("dirty") else "clean"
        match = "matches" if cr.get("matches") else "differs from"
        lines.append(f"Core HEAD: {cr['head']} ({state}) {match} baseline {cr.get('baseline')}")
    if report.get("manifest_limit"):
        lines.append("Limit: " + report["manifest_limit"])
    for item in errors:
        lines.append(f"ERROR: {item}")
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", type=Path, help="active VMaNGOS core checkout for read-only preflight/snapshot comparison")
    parser.add_argument("--allow-drafts", action="store_true", help="report added unpublished draft migrations as drafts (never as applied)")
    parser.add_argument("--manifest", type=Path, help="override manifest path (tests)")
    parser.add_argument("--profile", type=Path, help="override baseline profile path (tests)")
    parser.add_argument("--root", type=Path, help="override module root (tests)")
    args = parser.parse_args(argv)
    try:
        errors, report = check(args.root, args.core, args.manifest, args.profile, args.allow_drafts)
    except (OSError, ValueError) as exc:
        print(f"Migration policy check failed: {exc}", file=sys.stderr)
        return 1
    print(format_report(report, errors, args.allow_drafts))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
