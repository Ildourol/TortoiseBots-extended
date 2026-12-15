#!/usr/bin/env python3
"""Verify the supported VMaNGOS host and stage character migrations for review."""

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROFILE = ROOT / "data" / "vmangos" / "baseline.json"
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


def prepare(core, module, profile):
    verify_host(core)
    snapshot = core / profile["snapshot"]["path"]
    if file_digest(snapshot) != profile["snapshot"]["sha256"]:
        raise ValueError("world snapshot changed; re-audit the module world data before staging")
    for database, recorded in profile["migration_sha256"].items():
        if migration_digest(migration_files(module, database)) != recorded:
            raise ValueError(f"{database} migration inputs changed; review the port profile before staging")

    skipped = profile["skip_character_migrations"]
    staged = {}
    existing = {p.name[:14] for p in (core / "sql" / "migrations").glob("*_characters.sql")}
    for source in migration_files(module, "character"):
        if source.name in skipped:
            continue
        match = re.fullmatch(r"(\d{14})_char\.sql", source.name)
        if not match:
            raise ValueError(f"unexpected character migration name: {source.name}")
        version = match[1]
        if version in existing:
            raise ValueError(f"character migration ID {version} already exists in the target source")
        existing.add(version)
        staged[f"{version}_characters.sql"] = source
    return staged


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", type=Path, required=True, help="custom Turtle VMaNGOS core checkout")
    parser.add_argument("--output", type=Path, help="new directory for staged SQL; omit for read-only preflight")
    args = parser.parse_args(argv)
    try:
        profile = json.loads(PROFILE.read_text(encoding="utf-8"))
        staged = prepare(args.core, ROOT, profile)
        if args.output:
            output = args.output.resolve()
            if output.is_relative_to(args.core.resolve()) or output.is_relative_to(ROOT.resolve()):
                raise ValueError("choose a staging directory outside both source checkouts")
            output.mkdir()
            for name, source in staged.items():
                (output / name).write_bytes(source.read_bytes())
            # Record TortoiseBots character migrations in module_migrations rather than
            # characters.migrations so core CheckRequiredMigrations does not warn about
            # extra migration IDs outside src/shared/migrations_list.h.
            ledger_lines = [
                "-- Register staged TortoiseBots character migrations in core's `module_migrations`",
                "-- and remove them from core's `migrations` table if previously inserted there.",
                "CREATE TABLE IF NOT EXISTS `module_migrations` (",
                "  `module` varchar(128) NOT NULL,",
                "  `filename` varchar(255) NOT NULL,",
                "  `applied_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,",
                "  PRIMARY KEY (`module`, `filename`)",
                ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;",
                "",
                "INSERT IGNORE INTO `module_migrations` (`module`, `filename`) VALUES",
            ]
            sources = list(staged.values())
            for idx, source in enumerate(sources):
                sep = ";" if idx == len(sources) - 1 else ","
                ledger_lines.append(f"  ('TortoiseBots', '{source.name}'){sep}")
            ids = ", ".join(f"'{name[:14]}'" for name in staged)
            ledger_lines.extend([
                "",
                f"DELETE FROM `migrations` WHERE `id` IN ({ids});",
                "",
            ])
            (output / "register_module_migrations.sql").write_text(
                "\n".join(ledger_lines), encoding="utf-8"
            )
    except (OSError, ValueError) as error:
        print(f"VMaNGOS preflight failed: {error}", file=sys.stderr)
        return 1

    print(f"VMaNGOS source and world snapshot fingerprints match. Character migrations: {len(staged)}.")
    for file, reason in profile["skip_character_migrations"].items():
        print(f"Skip {file}: {reason}")
    print("World migrations: use the converted snapshot and pending core migrations.")
    print("Ledger: register staged character migrations in `characters`.`module_migrations` (not `characters`.`migrations`).")
    if args.output:
        print(f"Staged SQL and register_module_migrations.sql for review in {output}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
