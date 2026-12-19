#!/usr/bin/env python3
"""Verify the supported VMaNGOS host and stage character migrations for review."""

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
CONTRACT = {
    "modules/CMakeLists.txt": ("DISCOVERY", "POST_TARGETS"),
    "src/game/World.h": ("StartHeadlessSession", "StopHeadlessSession", "GetHeadlessSessionState"),
    "src/game/Server/SessionTransport.h": ("Network", "Headless"),
    "src/game/Server/HeadlessSessionMgr.cpp": ("ReclaimForNetwork", "PromotePending"),
    "src/game/Server/WorldSession.cpp": ("CanPacketSend", "CanPacketReceive", "IsHeadless()"),
    "src/game/Handlers/CharacterCreation.h": ("CreateCharacter(uint32 accountId",),
    "src/game/CollectionMgr.h": ("GetSpellId", "COLLECTION_MOUNT"),
    "src/game/LFT/LFTMgr.h": ("GetQueuedPlayers", "QueuePlayer", "AcceptOffer", "LeaveQueue"),
    "src/game/Battlegrounds/BattleGroundMgr.h": ("GetQueuedParticipants",),
}


def migration_files(root, database):
    return sorted((root / "data" / "sql" / database).glob("*.sql"))


def migration_digest(files):
    digest = hashlib.sha256()
    for path in files:
        digest.update(path.name.encode("utf-8"))
        digest.update(b"\0")
        # Git may normalize line endings when the donor is checked out on Windows.
        digest.update(path.read_text(encoding="utf-8").encode("utf-8"))
        digest.update(b"\0")
    return digest.hexdigest()


def file_digest(path):
    with path.open("rb") as stream:
        digest = hashlib.sha256()
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify_host(core):
    for name, tokens in CONTRACT.items():
        path = core / name
        if not path.is_file():
            raise ValueError(f"VMaNGOS host file missing: {name}")
        source = path.read_text(encoding="utf-8")
        for token in tokens:
            if token not in source:
                raise ValueError(f"VMaNGOS host contract missing {token} in {name}")
    characters = (core / "sql" / "characters.sql").read_text(encoding="utf-8")
    if not re.search(r"CREATE TABLE IF NOT EXISTS `migrations`\s*\(\s*`id`", characters):
        raise ValueError("unrecognized VMaNGOS character migration registry")


def check_manifest(module, profile, manifest_path=None):
    """Return immutable manifest entries; reject any change to recorded bytes/skip set."""
    manifest_path = Path(manifest_path) if manifest_path is not None else (module / "data" / "vmangos" / "manifest.json")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    entries = manifest.get("files")
    if not isinstance(entries, list) or not entries:
        raise ValueError("baseline manifest has no files list")
    by_path = {}
    skip = profile["skip_character_migrations"]
    for entry in entries:
        rel = entry.get("path", "")
        path = module / rel
        if rel in by_path:
            raise ValueError(f"duplicate manifest path: {rel}")
        by_path[rel] = entry
        if not path.is_file():
            raise ValueError(f"baseline migration file missing: {rel}")
        actual = file_digest(path)
        if actual != entry.get("sha256"):
            raise ValueError(f"baseline migration changed: {rel}")
        expected_size = entry.get("size")
        if expected_size is not None and path.stat().st_size != expected_size:
            raise ValueError(f"baseline migration size changed: {rel}")
    manifest_skip = {
        Path(rel).name: entry.get("reason")
        for rel, entry in by_path.items()
        if entry.get("database") == "character" and entry.get("status") == "skipped"
    }
    if manifest_skip != skip:
        raise ValueError("baseline skip map differs from manifest skip entries")
    return by_path


def core_revision_report(core, profile):
    """Read-only observation of the active host HEAD/dirty state vs the baseline pin."""
    info = {"head": None, "dirty": None, "baseline": profile.get("target_core_baseline"), "matches": None}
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


FORBIDDEN_MODULE_SQL = [
    ("DELIMITER directive", re.compile(r"(?im)^\s*DELIMITER\b")),
    ("version-comment statement", re.compile(r"/\*!")),
]


def _validate_draft_sql(source):
    text = source.read_text(encoding="utf-8", errors="replace")
    if not text.strip():
        raise ValueError(f"empty draft migration: {source.name}")
    for label, pattern in FORBIDDEN_MODULE_SQL:
        if pattern.search(text):
            raise ValueError(f"forbidden module SQL construct in draft {source.name}: {label}")


def prepare(core, module, profile, include_drafts=False):
    core = Path(core)
    module = Path(module)
    verify_host(core)
    snapshot = core / profile["snapshot"]["path"]
    if not snapshot.is_file() or file_digest(snapshot) != profile["snapshot"]["sha256"]:
        raise ValueError("world snapshot changed; re-audit the module world data before staging")
    manifest_entries = check_manifest(module, profile)
    manifest_paths = set(manifest_entries)
    # World SQL never stages here: any world delta is rejected even with
    # --include-drafts (post-snapshot world SQL needs its own reviewed flow).
    recorded_world = profile["migration_sha256"]["world"]
    if migration_digest(migration_files(module, "world")) != recorded_world:
        raise ValueError("world migration inputs changed; review the port profile before staging")
    if not include_drafts:
        if migration_digest(migration_files(module, "character")) != profile["migration_sha256"]["character"]:
            raise ValueError("character migration inputs changed; review the port profile before staging")
    else:
        # Even with approved draft additions, every immutable manifest file
        # must still match the aggregate baseline digest.
        immutable_char = [module / rel for rel in sorted(manifest_entries)
                          if manifest_entries[rel].get("database") == "character" and (module / rel).is_file()]
        if migration_digest(immutable_char) != profile["migration_sha256"]["character"]:
            raise ValueError("character manifest entries do not match baseline aggregate digest")
    skipped = profile["skip_character_migrations"]
    staged = {}
    existing = {p.name[:14] for p in (core / "sql" / "migrations").glob("*_characters.sql")}
    for source in migration_files(module, "character"):
        rel = f"data/sql/character/{source.name}"
        if source.name in skipped:
            if rel not in manifest_paths:
                raise ValueError(f"skipped migration changed or missing from manifest: {source.name}")
            continue
        if rel not in manifest_paths:
            if not include_drafts:
                raise ValueError(f"unpublished draft migration requires explicit approval: {source.name}")
            match = re.fullmatch(r"(\d{14})_char\.sql", source.name)
            if not match:
                raise ValueError(f"unexpected character migration name: {source.name}")
            version = match[1]
            if version in existing:
                raise ValueError(f"character migration ID {version} already exists in the target source")
            if any(entry.get("database") == "character" and entry.get("id") == version for entry in manifest_entries.values()):
                raise ValueError(f"draft migration ID {version} collides with immutable manifest entry")
            _validate_draft_sql(source)
            existing.add(version)
            staged[f"{version}_characters.sql"] = source
            continue
        match = re.fullmatch(r"(\d{14})_char\.sql", source.name)
        if not match:
            raise ValueError(f"unexpected character migration name: {source.name}")
        version = match[1]
        if version in existing:
            raise ValueError(f"character migration ID {version} already exists in the target source")
        existing.add(version)
        staged[f"{version}_characters.sql"] = source
    if not staged:
        raise ValueError("no character migrations selected for staging")
    return staged


def build_registration_sql(staged, cleanup_legacy_migrations=False):
    """Return module_migrations registration SQL; legacy cleanup is opt-in only."""
    sources = list(staged.values())
    if not sources:
        raise ValueError("no staged migrations to register")
    ledger_lines = [
        "-- Register staged TortoiseBots character migrations in core's `module_migrations`.",
        "-- Apply staged files and verify affected rows/tables BEFORE running this script.",
        "CREATE TABLE IF NOT EXISTS `module_migrations` (",
        "  `module` varchar(128) NOT NULL,",
        "  `filename` varchar(255) NOT NULL,",
        "  `applied_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,",
        "  PRIMARY KEY (`module`, `filename`)",
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;",
        "",
        "INSERT IGNORE INTO `module_migrations` (`module`, `filename`) VALUES",
    ]
    for idx, source in enumerate(sources):
        sep = ";" if idx == len(sources) - 1 else ","
        ledger_lines.append(f"  ('TortoiseBots', '{source.name}'){sep}")
    if cleanup_legacy_migrations:
        ids = ", ".join(f"'{name[:14]}'" for name in staged)
        ledger_lines.extend([
            "",
            "-- Legacy cleanup (opt-in): remove previously misplaced module IDs from core `migrations` only after review and backup.",
            f"DELETE FROM `migrations` WHERE `id` IN ({ids});",
        ])
    ledger_lines.append("")
    return "\n".join(ledger_lines)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", type=Path, required=True, help="custom Turtle VMaNGOS core checkout")
    parser.add_argument("--output", type=Path, help="new directory for staged SQL; omit for read-only preflight")
    parser.add_argument("--include-drafts", action="store_true", help="stage explicitly approved unpublished draft character migrations")
    parser.add_argument("--cleanup-legacy-migrations", action="store_true", help="also emit legacy characters.migrations cleanup DELETE in registration SQL")
    args = parser.parse_args(argv)
    try:
        profile = json.loads(PROFILE.read_text(encoding="utf-8"))
        staged = prepare(args.core, ROOT, profile, args.include_drafts)
        if args.output:
            output = args.output.resolve()
            if output.is_relative_to(args.core.resolve()) or output.is_relative_to(ROOT.resolve()):
                raise ValueError("choose a staging directory outside both source checkouts")
            if output.exists():
                raise ValueError("staging directory already exists; choose a new directory")
            output.mkdir(parents=True)
            for name, source in staged.items():
                (output / name).write_bytes(source.read_bytes())
            (output / "register_module_migrations.sql").write_text(
                build_registration_sql(staged, args.cleanup_legacy_migrations), encoding="utf-8", newline="\n"
            )
    except (OSError, ValueError, KeyError) as error:
        print(f"VMaNGOS preflight failed: {error}", file=sys.stderr)
        return 1

    print(f"VMaNGOS source and world snapshot fingerprints match. Character migrations: {len(staged)}.")
    rev = core_revision_report(args.core, profile)
    if rev["head"]:
        state = "dirty" if rev["dirty"] else "clean"
        relation = "matches" if rev["matches"] else "differs from"
        print(f"Core HEAD: {rev['head']} ({state}) {relation} baseline {rev['baseline']} (reported, not hidden).")
    for file, reason in profile["skip_character_migrations"].items():
        print(f"Skip {file}: {reason}")
    print("World migrations: use the converted snapshot and pending core migrations; post-snapshot module world SQL is not staged here.")
    print("Ledger: register staged character migrations in `characters`.`module_migrations` (not `characters`.`migrations`).")
    if args.output:
        print(f"Staged SQL and register_module_migrations.sql for review in {output}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
