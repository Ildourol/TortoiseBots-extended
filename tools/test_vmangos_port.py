import json
import tempfile
import unittest
from pathlib import Path

from prepare_vmangos_migrations import (
    CONTRACT,
    PROFILE,
    ROOT,
    build_registration_sql,
    file_digest,
    migration_digest,
    migration_files,
    prepare,
)


class VmangosMigrationTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        self.core = root / "core"
        self.module = root / "module"
        for name, tokens in CONTRACT.items():
            path = self.core / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("\n".join(tokens), encoding="utf-8")
        self.registry = self.core / "sql/characters.sql"
        self.registry.parent.mkdir()
        self.registry.write_text("CREATE TABLE IF NOT EXISTS `migrations` (\n  `id` varchar(255)\n);", encoding="utf-8")
        self.snapshot = self.core / "sql/world.7z"
        self.snapshot.write_bytes(b"fixture")
        self.core_migrations = self.core / "sql/migrations"
        self.core_migrations.mkdir()
        self.character = self.module / "data/sql/character"
        self.character.mkdir(parents=True)
        self.safe = self.character / "20260824090001_char.sql"
        self.safe.write_text("CREATE TABLE ai_playerbot_fixture (id INT);\n", encoding="utf-8")
        self.old = self.character / "20261108120000_char.sql"
        self.old.write_text("DELETE FROM migrations WHERE Module = 'TortoiseBots';\n", encoding="utf-8")
        self.profile = {
            "snapshot": {"path": "sql/world.7z", "sha256": file_digest(self.snapshot)},
            "migration_sha256": {db: migration_digest(migration_files(self.module, db))
                                 for db in ("character", "world")},
            "skip_character_migrations": {self.old.name: "old ledger cleanup"},
        }
        self._write_manifest()

    def _write_manifest(self):
        entries = []
        for database in ("world", "character"):
            for path in migration_files(self.module, database):
                rel = path.relative_to(self.module).as_posix()
                entry = {
                    "database": database,
                    "id": path.name[:14],
                    "source_name": path.name,
                    "path": rel,
                    "sha256": file_digest(path),
                    "size": path.stat().st_size,
                }
                if database == "character":
                    entry["staged_name"] = f"{path.name[:14]}_characters.sql"
                    if path.name in self.profile["skip_character_migrations"]:
                        entry["status"] = "skipped"
                        entry["reason"] = self.profile["skip_character_migrations"][path.name]
                    else:
                        entry["status"] = "active"
                else:
                    entry["status"] = "active"
                entries.append(entry)
        manifest = self.module / "data/vmangos/manifest.json"
        manifest.parent.mkdir(parents=True, exist_ok=True)
        manifest.write_text(json.dumps({"schema_version": 1, "files": entries}), encoding="utf-8")

    def test_selects_character_migrations_with_target_filenames(self):
        self.assertEqual(prepare(self.core, self.module, self.profile),
                         {"20260824090001_characters.sql": self.safe})

    def test_rejects_stale_world_snapshot(self):
        self.snapshot.write_bytes(b"other snapshot")
        with self.assertRaisesRegex(ValueError, "snapshot changed"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_unreviewed_sql_even_if_it_would_be_omitted(self):
        world = self.module / "data/sql/world"
        world.mkdir()
        (world / "20261201000000_world.sql").write_text("UPDATE creature_template SET npc_flags = 3;")
        with self.assertRaisesRegex(ValueError, "world migration inputs changed"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_changed_immutable_character_migration(self):
        self.safe.write_text("CREATE TABLE ai_playerbot_fixture (id BIGINT);\n", encoding="utf-8")
        # The immutable manifest records the original bytes and rejects even
        # when only the aggregate profile digest would be refreshed.
        self.profile["migration_sha256"]["character"] = migration_digest(migration_files(self.module, "character"))
        with self.assertRaisesRegex(ValueError, "baseline migration changed"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_removed_immutable_migration(self):
        self.old.unlink()
        self.profile["migration_sha256"]["character"] = migration_digest(migration_files(self.module, "character"))
        with self.assertRaisesRegex(ValueError, "baseline migration file missing"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_unapproved_draft_by_default(self):
        draft = self.character / "20261219000000_char.sql"
        draft.write_text("CREATE TABLE ai_playerbot_draft (id INT);\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "character migration inputs changed"):
            prepare(self.core, self.module, self.profile)
        # The draft is not recorded in the immutable manifest by the failed attempt.
        raw = (self.module / "data/vmangos/manifest.json").read_text(encoding="utf-8")
        self.assertNotIn(draft.name, raw)

    def test_include_drafts_stages_explicit_draft_without_resigning_baseline(self):
        draft = self.character / "20261219000000_char.sql"
        draft.write_text("CREATE TABLE ai_playerbot_draft (id INT);\n", encoding="utf-8")
        # The immutable baseline aggregate digest stays unchanged; the draft is
        # staged as an explicit addition, never marked as baseline/applied.
        staged = prepare(self.core, self.module, self.profile, include_drafts=True)
        self.assertIn("20261219000000_characters.sql", staged)

    def test_include_drafts_still_rejects_world_delta(self):
        world = self.module / "data/sql/world"
        world.mkdir()
        (world / "20261219000000_world.sql").write_text("SELECT 1;\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "world migration inputs changed"):
            prepare(self.core, self.module, self.profile, include_drafts=True)

    def test_include_drafts_rejects_forbidden_construct(self):
        draft = self.character / "20261219000000_char.sql"
        draft.write_text("DELIMITER $$\nCREATE PROCEDURE p() BEGIN SELECT 1; END$$\nDELIMITER ;\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "forbidden module SQL construct"):
            prepare(self.core, self.module, self.profile, include_drafts=True)

    def test_rejects_registered_source_id_collision(self):
        (self.core_migrations / "20260824090001_characters.sql").touch()
        with self.assertRaisesRegex(ValueError, "already exists"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_legacy_ledger_shape(self):
        self.registry.write_text("CREATE TABLE IF NOT EXISTS `migrations` (`Hash` VARCHAR(40));")
        with self.assertRaisesRegex(ValueError, "migration registry"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_old_module_layout(self):
        (self.core / "src/game/Server/SessionTransport.h").unlink()
        with self.assertRaisesRegex(ValueError, "host file missing: src/game/Server/SessionTransport.h"):
            prepare(self.core, self.module, self.profile)

    def test_line_endings_do_not_change_migration_fingerprint(self):
        digest = migration_digest([self.safe])
        self.safe.write_bytes(self.safe.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
        self.assertEqual(migration_digest([self.safe]), digest)

    def test_registration_sql_targets_module_migrations_without_cleanup_by_default(self):
        sql = build_registration_sql({"20260824090001_characters.sql": self.safe})
        self.assertIn("`module_migrations`", sql)
        self.assertIn("('TortoiseBots', '20260824090001_char.sql')", sql)
        self.assertNotIn("_characters.sql')", sql)
        self.assertNotIn("DELETE FROM", sql)

    def test_registration_sql_legacy_cleanup_is_opt_in(self):
        sql = build_registration_sql({"20260824090001_characters.sql": self.safe}, cleanup_legacy_migrations=True)
        self.assertIn("DELETE FROM `migrations` WHERE `id` IN ('20260824090001');", sql)

    def test_committed_inputs_match_port_profile_and_manifest(self):
        profile = json.loads(PROFILE.read_text(encoding="utf-8"))
        for database, digest in profile["migration_sha256"].items():
            with self.subTest(database=database):
                self.assertEqual(migration_digest(migration_files(ROOT, database)), digest)
        manifest = json.loads((ROOT / "data/vmangos/manifest.json").read_text(encoding="utf-8"))
        entries = manifest["files"]
        self.assertEqual(len(entries), sum(len(migration_files(ROOT, db)) for db in ("world", "character")))
        for entry in entries:
            self.assertEqual(file_digest(ROOT / entry["path"]), entry["sha256"])
        self.assertTrue(set(profile["skip_character_migrations"]).issubset(
            {path.name for path in migration_files(ROOT, "character")}))


if __name__ == "__main__":
    unittest.main()
