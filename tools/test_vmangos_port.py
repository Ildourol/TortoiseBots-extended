import json
import tempfile
import unittest
from pathlib import Path

from prepare_vmangos_migrations import CONTRACT, PROFILE, ROOT, file_digest, migration_digest, migration_files, prepare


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

    def test_rejects_registered_source_id_collision(self):
        (self.core_migrations / "20260824090001_characters.sql").touch()
        with self.assertRaisesRegex(ValueError, "already exists"):
            prepare(self.core, self.module, self.profile)

    def test_rejects_legacy_ledger_shape(self):
        self.registry.write_text("CREATE TABLE IF NOT EXISTS `migrations` (`Hash` VARCHAR(40));")
        with self.assertRaisesRegex(ValueError, "migration registry"):
            prepare(self.core, self.module, self.profile)

    def test_line_endings_do_not_change_migration_fingerprint(self):
        digest = migration_digest([self.safe])
        self.safe.write_bytes(self.safe.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
        self.assertEqual(migration_digest([self.safe]), digest)

    def test_committed_inputs_match_port_profile(self):
        profile = json.loads(PROFILE.read_text(encoding="utf-8"))
        for database, digest in profile["migration_sha256"].items():
            with self.subTest(database=database):
                self.assertEqual(migration_digest(migration_files(ROOT, database)), digest)
        self.assertTrue(set(profile["skip_character_migrations"]).issubset(
            {path.name for path in migration_files(ROOT, "character")}))


if __name__ == "__main__":
    unittest.main()
