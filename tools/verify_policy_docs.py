#!/usr/bin/env python3
"""Validate policy cross-references, OKF/master tracking layouts and non-recursive history."""

import argparse
import json
import re
import subprocess
import sys
from datetime import date
from pathlib import Path

try:
    import yaml
except ImportError:  # pragma: no cover - verify_okf already requires PyYAML
    yaml = None

ROOT = Path(__file__).resolve().parents[1]
POLICY_FILES = ["AGENTS.md", "CLAUDE.md", "AGENTIC_GUIDELINES.md", "CONTRIBUTING.md", "README.md"]
TRACKING_FILES = {"docs/PLANS.md", "docs/AUDITS.md", "docs/CHANGELOG_HISTORY.md"}
LINK_RE = re.compile(r"\[([^\]]+)\]\(([^)]+)\)")
HEX_RE = re.compile(r"^[0-9a-f]{7,40}$")
EM_DASH = "\u2014"
CRITICALITIES = {"Critical", "High", "Medium", "Low", "Unrated"}
CANDIDATE_STATUSES = {"Ported", "Covered", "In dump", "Partial", "Candidate", "Deferred", "Not Ported", "Superseded"}
CANDIDATE_PORTS = {
    "TortoiseWoW", "herzeleid1337", "mserajnik", "Shyalya", "T-imothy", "ileboi", "comfycraft",
    "Thorsten42", "mod-playerbots", "mod-dungeon-clear", "mod-ah-bot-plus", "vmangos", "TortoiseBots", "Local",
}
PLAN_TRACKER_HEADER = ["Plan", "Status", "Progress", "Port / Source", "Scope", "Linked commits", "Next step", "Criticality"]
COMPLETED_PLAN_HEADER = ["Plan", "Status", "Progress", "Port / Source", "Scope", "Linked commits", "Outcome / evidence", "Criticality"]
AUDIT_HEADER = ["Audit", "Date", "Status", "Progress", "Port / Source", "Scope", "Linked commits", "Outcome", "Criticality"]
CANDIDATE_HEADER = ["Port / Source", "Component", "Donor SHA", "Date", "Title", "Status", "Target / Evidence", "Criticality"]
LEDGER_HEADER = ["Date", "Commit", "Source category", "Subject"]
EXPECTED_SECTIONS = {
    "PLANS.md": ["Current plan", "Overview", "Plan tracker", "Completed plans",
                 "Plan timeline (newest first)", "Plan policy"],
    "CHANGELOG_HISTORY.md": ["Overview", "Timeline (newest first)", "Complete fork commit ledger (`origin/main..vmangos-bots`)",
                             "Verification summary (observed records only)", "How to update this file"],
}
REQUIRED_SKILLS = {
    "host-compatibility", "migration-management", "multi-agent-integration", "evidence-first-audit",
    "thread-performance-review", "module-development-verification",
}
REQUIRED_AGENTS = {
    "orchestrator", "policy-auditor", "migration-auditor", "host-compatibility-engineer",
    "builder-test-engineer", "independent-reviewer",
}
STALE_TOKENS = [
    "BUILD_LEGACY_PLAYERBOTS",
    "MASTER_CHANGELOG.md",
    "Archive Projects",
    "../../AGENTS.md",
]
REQUIRED_EXISTS = [
    "AGENTS.md", "CLAUDE.md", "AGENTIC_GUIDELINES.md", "CONTRIBUTING.md", "README.md",
    "docs/developers/vmangos-port.md", "docs/developers/vmangos-port-issue.md",
    "docs/developers/architecture.md", "docs/developers/host-api.md",
    "docs/developers/donor-hierarchy.md", "docs/developers/licensing-audit.md",
    "data/vmangos/baseline.json", "data/vmangos/manifest.json",
    "tools/verify_okf.py", "tools/verify_policy_docs.py", "tools/verify_migration_policy.py",
    "tools/prepare_vmangos_migrations.py", "tools/verify_penqle_host_contract.sh", "tools/verify_all.sh",
    "tools/test_vmangos_port.py", "tools/test_verify_migration_policy.py", "tools/test_verify_policy_docs.py",
]


def strip_markdown(text):
    text = text.replace("**", "").replace("`", "")
    text = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", text)
    return text.strip()


def split_table_row(line):
    line = line.strip()
    if not line.startswith("|"):
        return None
    if re.match(r"^\|[\s:|-]+\|?$", line):
        return None
    return [cell.strip() for cell in line.strip("|").split("|")]


def parse_tables(text):
    lines = text.splitlines()
    tables = []
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if line.startswith("|") and i + 1 < len(lines) and re.match(r"^\|[\s:|-]+\|?$", lines[i + 1].strip()):
            header = split_table_row(line) or []
            rows = []
            j = i + 2
            while j < len(lines) and lines[j].strip().startswith("|"):
                cells = split_table_row(lines[j])
                if cells:
                    rows.append((j + 1, cells))
                j += 1
            tables.append((i + 1, header, rows, j))
            i = j
        else:
            i += 1
    return tables


def check_links(root):
    errors = []
    root = Path(root)
    files = [root / name for name in POLICY_FILES if (root / name).is_file()]
    for base in ("skills", "agents"):
        directory = root / ".agents" / base
        if directory.is_dir():
            files.extend(sorted(directory.glob("**/*.md")))
    for path in files:
        text = path.read_text(encoding="utf-8")
        rel = path.relative_to(root).as_posix()
        # Ignore links inside fenced code blocks / inline code.
        fenced = re.sub(r"```.*?```", "", text, flags=re.S)
        fenced = re.sub(r"`[^`\n]*`", "", fenced)
        for _, href in LINK_RE.findall(fenced):
            if href.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = href.split("#")[0]
            if not target:
                continue
            if not (path.parent / target).resolve().exists():
                errors.append(f"{rel}: broken link [{href}]")
        for token in STALE_TOKENS:
            if token in text:
                errors.append(f"{rel}: stale policy token '{token}'")
    # Required declarations in root policy.
    agents = (root / "AGENTS.md").read_text(encoding="utf-8") if (root / "AGENTS.md").is_file() else ""
    for needle in ["Active VMaNGOS host", "Original Turtle host", "Original module", "non-recursive", "module_migrations", "vmangos-bots"]:
        if needle.lower() not in agents.lower():
            errors.append(f"AGENTS.md: missing required policy declaration '{needle}'")
    # Skills and agent definitions exist and have valid frontmatter.
    for skill in sorted(REQUIRED_SKILLS):
        p = root / ".agents" / "skills" / skill / "SKILL.md"
        if not p.is_file():
            errors.append(f"missing skill: {p.relative_to(root).as_posix()}")
            continue
        fm = _frontmatter(p)
        if not fm or fm.get("name") != skill or not fm.get("description"):
            errors.append(f"invalid skill frontmatter: {p.relative_to(root).as_posix()}")
    for agent in sorted(REQUIRED_AGENTS):
        p = root / ".agents" / "agents" / f"{agent}.md"
        if not p.is_file():
            errors.append(f"missing agent definition: {p.relative_to(root).as_posix()}")
            continue
        fm = _frontmatter(p)
        if not fm or fm.get("name") != agent or not fm.get("description"):
            errors.append(f"invalid agent frontmatter: {p.relative_to(root).as_posix()}")
    return errors


def _frontmatter(path):
    if yaml is None:
        return {}
    text = path.read_text(encoding="utf-8")
    match = re.match(r"^---\s*\n(.*?)\n---\s*\n", text, re.DOTALL)
    if not match:
        return {}
    try:
        data = yaml.safe_load(match.group(1))
        return data if isinstance(data, dict) else {}
    except yaml.YAMLError:
        return {}


def _git(root, *args):
    return subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True, timeout=20)


def sha_ok(root, sha):
    if not HEX_RE.match(sha):
        return False
    result = _git(root, "rev-parse", "--verify", f"{sha}^{{commit}}")
    if result.returncode != 0:
        return False
    reachable = _git(root, "merge-base", "--is-ancestor", sha, "HEAD")
    return reachable.returncode == 0


def check_tracking(root, manifest_path=None, verify_git=True, check_doc_links=True):
    errors = []
    root = Path(root)
    docs = root / "docs"
    manifest_path = Path(manifest_path) if manifest_path else docs / "manifest.yaml"
    if yaml is None:
        return ["PyYAML is required"]
    if not manifest_path.is_file():
        return [f"missing manifest: {manifest_path}"]
    try:
        manifest = yaml.safe_load(manifest_path.read_text(encoding="utf-8")) or {}
    except yaml.YAMLError as exc:
        return [f"manifest YAML error: {exc}"]
    nodes = manifest.get("nodes")
    if not isinstance(nodes, list) or not nodes:
        errors.append("manifest has no nodes list")
    else:
        ids = {}
        for node in nodes:
            if not isinstance(node, dict) or not node.get("id") or not node.get("path"):
                errors.append(f"manifest node invalid: {node}")
                continue
            if node["id"] in ids:
                errors.append(f"duplicate manifest node id: {node['id']}")
            ids[node["id"]] = node
            path = docs / node["path"]
            if not path.is_file():
                errors.append(f"manifest node path missing: {node['path']}")
                continue
            fm = _frontmatter(path)
            if fm.get("id") != node["id"]:
                errors.append(f"manifest id mismatch for {node['path']}: {node['id']} != {fm.get('id')}")
            if node.get("category") and fm.get("category") != node.get("category"):
                errors.append(f"manifest category mismatch for {node['path']}")
        for ep, rel in (manifest.get("entrypoints") or {}).items():
            if not (docs / rel).is_file():
                errors.append(f"manifest entrypoint missing: {ep} -> {rel}")

    # OKF frontmatter & links for docs.
    for md in sorted(docs.glob("**/*.md")):
        text = md.read_text(encoding="utf-8")
        rel = md.relative_to(docs).as_posix()
        fenced = re.sub(r"```.*?```", "", text, flags=re.S)
        fenced = re.sub(r"`[^`\n]*`", "", fenced)
        for _, href in LINK_RE.findall(fenced):
            if not check_doc_links:
                break
            if href.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = href.split("#")[0]
            if target and not (md.parent / target).resolve().exists():
                errors.append(f"{rel}: broken internal markdown link [{href}]")
        if md.name != "README.md":
            fm = _frontmatter(md)
            for key in ("id", "title", "category", "summary", "tags"):
                if not fm.get(key):
                    errors.append(f"{rel}: missing frontmatter field '{key}'")
            if fm.get("id") and (fm.get("id") not in {n.get("id") for n in (nodes or []) if isinstance(n, dict)}):
                errors.append(f"{rel}: frontmatter id '{fm.get('id')}' is not registered in docs/manifest.yaml")

    for name in ("PLANS.md", "AUDITS.md", "CHANGELOG_HISTORY.md"):
        path = docs / name
        if not path.is_file():
            errors.append(f"missing tracking master: docs/{name}")
            continue
        text = path.read_text(encoding="utf-8")
        fm = _frontmatter(path)
        expected_id = {"PLANS.md": "plans", "AUDITS.md": "audits", "CHANGELOG_HISTORY.md": "changelog-history"}[name]
        if fm.get("id") != expected_id:
            errors.append(f"{name}: frontmatter id must be '{expected_id}'")
        actual_sections = re.findall(r"^## (.+)$", text, flags=re.M)
        expected = EXPECTED_SECTIONS.get(name)
        # Compare fixed top-level sections in order; allow extra detailed audit
        # sections only in AUDITS between Audit tracker and Port Candidates.
        if name == "AUDITS.md":
            # Fixed order: Current audit, Overview, Source repository index (...),
            # Audit tracker, [free-form detailed audit sections], Port Candidates,
            # Audit timeline (newest first), Audit policy.
            ok = (
                len(actual_sections) >= 7
                and actual_sections[0] == "Current audit"
                and actual_sections[1] == "Overview"
                and actual_sections[2].startswith("Source repository index")
                and actual_sections[3] == "Audit tracker"
                and actual_sections[-3:] == ["Port Candidates", "Audit timeline (newest first)", "Audit policy"]
            )
            if not ok:
                errors.append(f"{name}: top-level sections/order changed: {actual_sections}")
        elif actual_sections != expected:
            errors.append(f"{name}: top-level sections/order changed: {actual_sections}")
        tables = parse_tables(text)
        headers = [t[1] for t in tables]
        if name == "PLANS.md":
            for header in (PLAN_TRACKER_HEADER, COMPLETED_PLAN_HEADER):
                if header not in headers:
                    errors.append(f"{name}: missing/altered table header: {header}")
        elif name == "AUDITS.md":
            for header in (AUDIT_HEADER, CANDIDATE_HEADER):
                if header not in headers:
                    errors.append(f"{name}: missing/altered table header: {header}")
        elif name == "CHANGELOG_HISTORY.md":
            if LEDGER_HEADER not in headers:
                errors.append(f"{name}: missing/altered ledger table header: {LEDGER_HEADER}")
        # Validate tables with known headers.
        for line_no, header, rows, end in tables:
            for row_no, cells in rows:
                _check_row(name, root, header, cells, row_no, errors, verify_git)
            if name == "CHANGELOG_HISTORY.md" and header == LEDGER_HEADER:
                # Ledger is bound by the section it belongs to; its rows must be contiguous.
                pass
        if name == "CHANGELOG_HISTORY.md":
            _check_ledger_contiguous(text, errors)
        _check_timelines(name, text, errors)
        _check_current_paragraph(name, text, errors)
        # Coding IDs in plan/audit names.
        for header_name in (PLAN_TRACKER_HEADER, COMPLETED_PLAN_HEADER, AUDIT_HEADER):
            for _, header, rows, _ in tables:
                if header == header_name:
                    for row_no, cells in rows:
                        if cells and re.match(r"^[A-Z]{1,4}-?\d+[:\s-]", strip_markdown(cells[0])):
                            errors.append(f"{name}:{row_no}: coded plan/audit ID not allowed: {cells[0]}")

    # Ledger coverage of substantive commits (tracking-only commits are exempt).
    if verify_git and (root / ".git").exists():
        try:
            commits = _git(root, "rev-list", "origin/main..HEAD").stdout.split()
            ledger = _ledger_rows(docs / "CHANGELOG_HISTORY.md")
            ledger_shas = {row[1].strip("`")[:40] for row in ledger if len(row) > 1}
            for sha in commits:
                full = _git(root, "rev-parse", sha).stdout.strip()
                files = _git(root, "diff-tree", "--no-commit-id", "--name-only", "-r", full).stdout.splitlines()
                if not files:
                    continue
                substantive = any(f.strip() not in TRACKING_FILES for f in files if f.strip())
                recorded = any(sha.startswith(s) or s.startswith(sha) for s in ledger_shas)
                if substantive and not recorded:
                    errors.append(f"substantive commit missing from history ledger: {sha[:9]}")
        except (OSError, subprocess.SubprocessError):
            errors.append("git ledger coverage check could not run")
    return errors


def _check_row(doc, root, header, cells, line_no, errors, verify_git):
    if len(cells) != len(header):
        errors.append(f"{doc}:{line_no}: table has {len(cells)} cells, expected {len(header)}")
        return
    record = dict(zip(header, [strip_markdown(c) for c in cells]))
    if "Progress" in record:
        m = re.fullmatch(r"(\d{1,3})%", record["Progress"])
        if not m or not 0 <= int(m.group(1)) <= 100:
            errors.append(f"{doc}:{line_no}: invalid Progress '{record['Progress']}'")
    if "Criticality" in record and record["Criticality"] not in CRITICALITIES:
        errors.append(f"{doc}:{line_no}: invalid Criticality '{record['Criticality']}'")
    if "Linked commits" in record:
        value = record["Linked commits"]
        if value not in ("", "\u2014"):
            tokens = [t.strip() for t in value.split(",") if t.strip()]
            for token in tokens:
                if not HEX_RE.match(token):
                    errors.append(f"{doc}:{line_no}: Linked commits must contain only component SHAs: '{token}'")
                elif verify_git and not sha_ok(root, token):
                    errors.append(f"{doc}:{line_no}: unverified/unreachable linked commit: {token}")
    if "Status" in record and "Donor SHA" in header:
        if record["Status"] not in CANDIDATE_STATUSES:
            errors.append(f"{doc}:{line_no}: invalid Port Candidates status '{record['Status']}'")
        if record["Port / Source"] not in CANDIDATE_PORTS:
            errors.append(f"{doc}:{line_no}: invalid Port / Source '{record['Port / Source']}'")
        donor = record.get("Donor SHA", "")
        if donor and not HEX_RE.match(donor) and donor not in ("\u2014", "-"):
            errors.append(f"{doc}:{line_no}: invalid Donor SHA '{donor}'")
    if header == LEDGER_HEADER:
        date_value = record.get("Date", "")
        try:
            if not re.fullmatch(r"\d{4}-\d{2}-\d{2}", date_value):
                raise ValueError
            date.fromisoformat(date_value)
        except ValueError:
            errors.append(f"{doc}:{line_no}: invalid ledger date '{date_value}'")
        sha = record.get("Commit", "").strip("`")
        if not HEX_RE.match(sha):
            errors.append(f"{doc}:{line_no}: invalid ledger commit '{record.get('Commit')}'")
        elif verify_git and not sha_ok(root, sha):
            errors.append(f"{doc}:{line_no}: ledger commit does not resolve/reach HEAD: {sha}")
        category = record.get("Source category", "")
        if not re.match(r"^(Local|TortoiseBots|ileboi|comfycraft|Shyalya|T-imothy|mod-playerbots|mod-dungeon-clear|mod-ah-bot-plus|vmangos|TortoiseWoW|herzeleid1337|mserajnik|Thorsten42)(\b|\s|\(|$)", category):
            errors.append(f"{doc}:{line_no}: ledger source category must start with a fixed Port / Source category: '{category}'")


def _check_ledger_contiguous(text, errors):
    lines = text.splitlines()
    in_ledger = False
    saw_blank = False
    rows = 0
    for idx, line in enumerate(lines, 1):
        if line.startswith("## "):
            if in_ledger:
                break
            in_ledger = "ledger" in line.lower()
            continue
        if not in_ledger:
            continue
        stripped = line.strip()
        if stripped.startswith("|"):
            if saw_blank and rows > 0:
                errors.append(f"CHANGELOG_HISTORY.md:{idx}: blank line splits the commit ledger table")
                saw_blank = False
            rows += 1
        elif stripped == "":
            if rows > 0:
                saw_blank = True
        else:
            if rows > 0:
                break


def _ledger_rows(path):
    if not path.is_file():
        return []
    rows = []
    for _, header, table_rows, _ in parse_tables(path.read_text(encoding="utf-8")):
        if header == LEDGER_HEADER:
            for _, cells in table_rows:
                rows.append([strip_markdown(c) for c in cells])
    return rows


def _check_timelines(doc, text, errors):
    lines = text.splitlines()
    in_timeline = False
    sections = []
    current = None
    for idx, line in enumerate(lines, 1):
        if line.startswith("## "):
            in_timeline = "timeline" in line.lower()
            current = None
            continue
        if not in_timeline:
            continue
        if line.startswith("### "):
            current = {"line": idx, "heading": line[4:].strip(), "body": []}
            sections.append(current)
        elif current is not None:
            current["body"].append((idx, line))
    previous_date = None
    for section in sections:
        heading = section["heading"]
        m = re.match(r"^(\d{4}-\d{2}-\d{2}) " + EM_DASH + r" (.+)$", heading)
        if not m:
            errors.append(f"{doc}:{section['line']}: timeline heading must be '### YYYY-MM-DD \u2014 Title' (em dash): {heading}")
            continue
        try:
            date.fromisoformat(m.group(1))
        except ValueError:
            errors.append(f"{doc}:{section['line']}: invalid timeline date: {m.group(1)}")
            continue
        if previous_date is not None and m.group(1) > previous_date:
            errors.append(f"{doc}:{section['line']}: timeline not newest-first")
        previous_date = m.group(1)
        if doc == "AUDITS.md":
            first = next(((n, l) for n, l in section["body"] if l.strip()), (None, ""))
            if not re.match(r"^- Criticality: (Critical|High|Medium|Low|Unrated)\b", first[1]):
                errors.append(f"{doc}:{section['line']}: audit timeline entry must start with column-0 '- Criticality: <level>'")


def _check_current_paragraph(doc, text, errors):
    heading = {"PLANS.md": "Current plan", "AUDITS.md": "Current audit"}.get(doc)
    if not heading:
        return
    matches = list(re.finditer(rf"^## {re.escape(heading)}\s*$", text, flags=re.M))
    if len(matches) != 1:
        errors.append(f"{doc}: must have exactly one '## {heading}' section")
        return
    tail = text[matches[0].end():]
    body = re.split(r"^## ", tail, maxsplit=1, flags=re.M)[0]
    paragraphs = [p.strip() for p in re.split(r"\n\s*\n", body) if p.strip()]
    if len(paragraphs) != 1:
        errors.append(f"{doc}: '## {heading}' must contain exactly one paragraph (found {len(paragraphs)})")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, help="override repository root (tests)")
    parser.add_argument("--manifest", type=Path, help="override docs/manifest.yaml (tests)")
    parser.add_argument("--no-git", action="store_true", help="skip git SHA/ledger coverage checks (tests)")
    args = parser.parse_args(argv)
    root = args.root or ROOT
    errors = []
    missing = [rel for rel in REQUIRED_EXISTS if not (root / rel).is_file()]
    for rel in missing:
        errors.append(f"required file missing: {rel}")
    if not missing:
        errors.extend(check_links(root))
    errors.extend(check_tracking(root, args.manifest, verify_git=not args.no_git))
    if errors:
        print(f"Policy/tracking verification FAILED with {len(errors)} error(s):")
        for error in errors:
            print(f"  - {error}")
        return 1
    print("Policy/tracking verification PASSED (policy links/skills/agents, OKF manifest, master layouts/timelines/SHAs and ledger coverage).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
