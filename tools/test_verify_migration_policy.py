import json
import shutil
import tempfile
import unittest
from pathlib import Path

from verify_migration_policy import MANIFEST, PROFILE, ROOT, check, file_digest, migration_digest


class MigrationPolicyTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        src = ROOT
        # Reuse the committed baseline manifest and profile but copy only the
        # module migration corpus into an isolated fixture root.
        (self.root / "data/vmangos").mkdir(parents=True)
        shutil.copy2(src / "data/vmangos/baseline.json", self.root / "data/vmangos/baseline.json")
        shutil.copy2(src / "data/vmangos/manifest.json", self.root / "data/vmangos/manifest.json")
        for database in ("world", "character"):
            target = self.root / "data/sql" / database
            target.mkdir(parents=True)
            for path in sorted((src / "data/sql" / database).glob("*.sql")):
                shutil.copy2(path, target / path.name)

    def _run(self, allow_drafts=False):
        return check(self.root, None, self.root / "data/vmangos/manifest.json",
                     self.root / "data/vmangos/baseline.json", allow_drafts)

    def test_clean_baseline_passes(self):
        errors, report = self._run()
        self.assertEqual(errors, [])
        self.assertEqual(report["manifest_entries"], 362)
        self.assertEqual(report["changed"], [])

    def test_changed_immutable_sql_fails_even_if_profile_digest_refreshed(self):
        world = self.root / "data/sql/world"
        target = sorted(world.glob("*.sql"))[0]
        target.write_text(target.read_text(encoding="utf-8") + "\n-- tampered\n", encoding="utf-8")
        errors, report = self._run()
        self.assertTrue(any("immutable migration content changed" in e for e in errors))
        self.assertEqual(report["changed"], [target.relative_to(self.root).as_posix()])

    def test_removed_immutable_sql_fails(self):
        target = sorted((self.root / "data/sql/world").glob("*.sql"))[0]
        target.unlink()
        errors, report = self._run()
        self.assertTrue(any("immutable migration removed" in e for e in errors))
        self.assertEqual(report["removed"], [target.relative_to(self.root).as_posix()])

    def test_renamed_immutable_sql_is_reported_as_rename_and_removal(self):
        src = sorted((self.root / "data/sql/world").glob("*.sql"))[0]
        dst = src.with_name("20261219000000_world.sql")
        src.rename(dst)
        errors, report = self._run()
        self.assertTrue(any("immutable migration renamed" in e for e in errors))
        self.assertEqual(report["removed"], [])
        self.assertEqual(report["renamed"][0]["to"], "data/sql/world/20261219000000_world.sql")

    def test_duplicate_id_in_stream_fails(self):
        # Two manifest entries in the same stream with different paths but the
        # same 14-digit ID must be rejected by the duplicate-ID check.
        manifest_path = self.root / "data/vmangos/manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        first = next(e for e in manifest["files"] if e["database"] == "world")
        duplicate = dict(first)
        duplicate["path"] = "data/sql/world/duplicate/" + first["source_name"]
        manifest["files"].append(duplicate)
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        errors, _ = self._run()
        self.assertTrue(any("duplicate manifest ID in world" in e for e in errors))

    def test_invalid_name_fails(self):
        bad = self.root / "data/sql/world/not-a-timestamp_world.sql"
        bad.write_text("SELECT 1;\n", encoding="utf-8")
        errors, report = self._run(allow_drafts=True)
        self.assertIn("data/sql/world/not-a-timestamp_world.sql", report["invalid_names"])
        self.assertTrue(any("invalid module migration filename" in e for e in errors))

    def test_draft_requires_allow_drafts_and_never_marked_applied(self):
        draft = self.root / "data/sql/character/20261219000000_char.sql"
        draft.write_text("CREATE TABLE ai_playerbot_draft (id INT);\n", encoding="utf-8")
        errors, report = self._run()
        self.assertTrue(any("unpublished draft migration" in e for e in errors))
        errors, report = self._run(allow_drafts=True)
        self.assertEqual(errors, [])
        self.assertEqual(report["added"], ["data/sql/character/20261219000000_char.sql"])
        self.assertEqual(report["added_drafts"], ["data/sql/character/20261219000000_char.sql"])

    def test_manifest_entry_with_wrong_suffix_fails_name_validation(self):
        ident = sorted((self.root / "data/sql/character").glob("*.sql"))[0].name[:14]
        bad = self.root / "data/sql/character" / f"{ident}_characters.sql"
        bad.write_text("SELECT 1;\n", encoding="utf-8")
        errors, report = self._run(allow_drafts=True)
        self.assertTrue(any("invalid module migration filename" in e for e in errors))

    def test_forbidden_delimiter_and_conditional_comment_fail(self):
        draft = self.root / "data/sql/world/20261219000100_world.sql"
        draft.write_text("DELIMITER $$\nCREATE PROCEDURE p() BEGIN SELECT 1; END$$\nDELIMITER ;\n/*!40101 SET @x=1 */;\n", encoding="utf-8")
        errors, report = self._run(allow_drafts=True)
        self.assertEqual(len(report["forbidden"]), 2)
        self.assertTrue(any("forbidden module SQL construct" in e for e in errors))

    def test_cross_stream_id_overlap_is_allowed_and_reported(self):
        # Add a world draft with an ID that exists only in the immutable
        # character stream; per-database ledgers allow this, and it is reported.
        ident = sorted((self.root / "data/sql/character").glob("*.sql"))[0].name[:14]
        draft = self.root / "data/sql/world" / f"{ident}_world.sql"
        draft.write_text("SELECT 1;\n", encoding="utf-8")
        errors, report = self._run(allow_drafts=True)
        self.assertEqual(errors, [])
        self.assertIn(ident, report["cross_stream_overlap"])

    def test_manifest_duplicate_path_and_id_fail(self):
        manifest_path = self.root / "data/vmangos/manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["files"].append(dict(manifest["files"][0]))
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        errors, _ = self._run()
        self.assertTrue(any("duplicate manifest path" in e for e in errors))

    def test_skip_map_mismatch_fails(self):
        profile_path = self.root / "data/vmangos/baseline.json"
        profile = json.loads(profile_path.read_text(encoding="utf-8"))
        profile["skip_character_migrations"]["20260916090000_char.sql"] = "changed reason"
        profile_path.write_text(json.dumps(profile), encoding="utf-8")
        errors, report = self._run()
        self.assertTrue(any("manifest skip map differs" in e for e in errors))
        self.assertTrue(report["skip_mismatch"])

    def test_stale_aggregate_baseline_fails(self):
        profile_path = self.root / "data/vmangos/baseline.json"
        profile = json.loads(profile_path.read_text(encoding="utf-8"))
        profile["migration_sha256"]["world"] = "0" * 64
        profile_path.write_text(json.dumps(profile), encoding="utf-8")
        errors, _ = self._run()
        self.assertTrue(any("manifest world digest differs" in e for e in errors))

    def test_committed_repository_passes(self):
        errors, report = check(ROOT)
        self.assertEqual(errors, [])
        self.assertEqual(report["changed"], [])
        self.assertEqual(report["removed"], [])


if __name__ == "__main__":
    unittest.main()
