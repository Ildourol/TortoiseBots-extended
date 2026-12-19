import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from verify_policy_docs import ROOT, check_links, check_tracking


class PolicyDocsTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        for rel in ("AGENTS.md", "CLAUDE.md", "AGENTIC_GUIDELINES.md", "CONTRIBUTING.md", "README.md"):
            shutil.copy2(ROOT / rel, self.root / rel)
        shutil.copytree(ROOT / "docs", self.root / "docs")
        shutil.copytree(ROOT / ".agents", self.root / ".agents")

    def _tracking(self, verify_git=False, check_doc_links=False):
        return check_tracking(self.root, self.root / "docs/manifest.yaml", verify_git=verify_git, check_doc_links=check_doc_links)

    def test_links_and_skills_clean(self):
        self.assertEqual(check_links(self.root), [])
        self.assertEqual(self._tracking(), [])

    def test_missing_skill_fails(self):
        shutil.rmtree(self.root / ".agents/skills/host-compatibility")
        errors = check_links(self.root)
        self.assertTrue(any("missing skill" in e for e in errors))

    def test_broken_policy_link_fails(self):
        p = self.root / "AGENTS.md"
        p.write_text(p.read_text(encoding="utf-8") + "\n[bad](docs/does-not-exist.md)\n", encoding="utf-8")
        errors = check_links(self.root)
        self.assertTrue(any("broken link" in e for e in errors))

    def test_missing_realm_policy_parent_link_token_fails(self):
        p = self.root / "AGENTS.md"
        p.write_text(p.read_text(encoding="utf-8") + "\nSee [realm](../../AGENTS.md).\n", encoding="utf-8")
        errors = check_links(self.root)
        self.assertTrue(any("stale policy token" in e for e in errors))

    def test_manifest_duplicate_node_fails(self):
        manifest = self.root / "docs/manifest.yaml"
        text = manifest.read_text(encoding="utf-8")
        text = text.replace("  - id: plans\n", "  - id: plans\n    path: PLANS.md\n    category: developers\n    summary: dup\n  - id: plans\n", 1)
        manifest.write_text(text, encoding="utf-8")
        errors = self._tracking()
        self.assertTrue(any("duplicate manifest node id" in e for e in errors))

    def _edit(self, name, old, new, count=1):
        p = self.root / "docs" / name
        text = p.read_text(encoding="utf-8")
        self.assertIn(old, text)
        p.write_text(text.replace(old, new, count), encoding="utf-8")

    def test_altered_table_header_fails(self):
        self._edit("PLANS.md", "| Plan | Status | Progress | Port / Source | Scope | Linked commits | Next step | Criticality |",
                   "| Plan | Status | Progress | Port / Source | Scope | Linked commits | Next step | Priority |")
        errors = self._tracking()
        self.assertTrue(any("missing/altered table header" in e for e in errors))

    def test_swapped_section_order_fails(self):
        p = self.root / "docs/PLANS.md"
        text = p.read_text(encoding="utf-8")
        head, rest = text.split("## Plan timeline (newest first)", 1)
        # Move policy before timeline (order changed).
        policy_idx = rest.index("## Plan policy")
        timeline_part = rest[:policy_idx]
        policy_part = rest[policy_idx:]
        p.write_text(head + policy_part + "\n" + "## Plan timeline (newest first)" + timeline_part, encoding="utf-8")
        errors = self._tracking()
        self.assertTrue(any("top-level sections/order changed" in e for e in errors))

    def test_audits_detail_sections_and_index_date_may_change(self):
        p = self.root / "docs/AUDITS.md"
        text = p.read_text(encoding="utf-8")
        text = text.replace("## Source repository index (observed 2026-12-17)", "## Source repository index (observed 2026-12-19)")
        p.write_text(text, encoding="utf-8")
        self.assertEqual(self._tracking(), [])

    def test_invalid_progress_and_criticality_fail(self):
        self._edit("PLANS.md", "| In progress | 70% | T-imothy / Shyalya / ileboi |", "| In progress | 170% | T-imothy / Shyalya / ileboi |")
        self._edit("PLANS.md", "| In-game verification of navmesh guard, taxi departure match, and chase angle; compile/link + runtime verification of the MoveMap guard (`61e6256ba`); source review and VMaNGOS Release x64 link + CLI smoke checks recorded; preserve decision cadence, action priorities, and explicit orders. | High |",
                   "| In-game verification of navmesh guard, taxi departure match, and chase angle; compile/link + runtime verification of the MoveMap guard (`61e6256ba`); source review and VMaNGOS Release x64 link + CLI smoke checks recorded; preserve decision cadence, action priorities, and explicit orders. | Priority |")
        errors = self._tracking()
        self.assertTrue(any("invalid Progress" in e for e in errors))
        self.assertTrue(any("invalid Criticality" in e for e in errors))

    def test_invalid_linked_commit_sha_fails(self):
        self._edit("PLANS.md", "| 628c0908f, bf6a975d1, 8bee85e0b, 61e6256ba |", "| 628c0908f, deadbeef123 |")
        errors = self._tracking(verify_git=True)
        self.assertTrue(any("unverified/unreachable linked commit" in e for e in errors))

    def test_broken_internal_doc_link_fails(self):
        p = self.root / "docs/PLANS.md"
        p.write_text(p.read_text(encoding="utf-8") + "\n[missing](does-not-exist.md)\n", encoding="utf-8")
        errors = self._tracking(check_doc_links=True)
        self.assertTrue(any("broken internal markdown link" in e for e in errors))

    def test_donor_sha_in_linked_commits_fails(self):
        self._edit("PLANS.md", "| 628c0908f, bf6a975d1, 8bee85e0b, 61e6256ba |", "| 628c0908f, not-a-sha |")
        errors = self._tracking()
        self.assertTrue(any("Linked commits must contain only component SHAs" in e for e in errors))

    def test_dash_placeholder_in_linked_commits_fails(self):
        self._edit("PLANS.md", "| No landed commits yet. Stable approach point", "| No landed commits yet. Stable approach point") if False else None
        p = self.root / "docs/PLANS.md"
        text = p.read_text(encoding="utf-8")
        marker = "| Licensing audit & release gate | Open | 0% | Multiple | Licensing audit and release gate |"
        self.assertIn(marker, text)
        text = text.replace("| Licensing audit & release gate | Open | 0% | Multiple | Licensing audit and release gate | \u2014 |",
                            "| Licensing audit & release gate | Open | 0% | Multiple | Licensing audit and release gate | - |")
        p.write_text(text, encoding="utf-8")
        errors = self._tracking()
        self.assertTrue(any("Linked commits must contain only component SHAs" in e for e in errors))

    def test_invalid_candidate_status_and_port_fail(self):
        self._edit("AUDITS.md", "| T-imothy | TortoiseBots | b68dddd3 | 2026-09-05 | Fix bot travel oscillation and taxi liveness | Candidate |",
                   "| T-imothy | TortoiseBots | b68dddd3 | 2026-09-05 | Fix bot travel oscillation and taxi liveness | pending |")
        errors = self._tracking()
        self.assertTrue(any("invalid Port Candidates status" in e for e in errors))

    def test_literal_question_mark_timeline_separator_fails(self):
        self._edit("PLANS.md", "### 2026-12-18 \u2014 AhBot and Pathfinding safety fixes", "### 2026-12-18 ? AhBot and Pathfinding safety fixes")
        errors = self._tracking()
        self.assertTrue(any("timeline heading must be" in e for e in errors))

    def test_timeline_not_newest_first_fails(self):
        p = self.root / "docs/PLANS.md"
        text = p.read_text(encoding="utf-8")
        # reorder newest two entries so older appears first
        n1 = text.index("### 2026-12-18")
        n2 = text.index("### 2026-12-17")
        n3 = text.index("### 2026-12-16")
        text = text[:n1] + text[n2:n3] + text[n1:n2] + text[n3:]
        p.write_text(text, encoding="utf-8")
        errors = self._tracking()
        self.assertTrue(any("timeline not newest-first" in e for e in errors))

    def test_audit_timeline_missing_criticality_fails(self):
        self._edit("AUDITS.md", "### 2026-12-18 \u2014 AhBot and Pathfinding safety fixes\n- Criticality: High\n",
                   "### 2026-12-18 \u2014 AhBot and Pathfinding safety fixes\n- Landed\n")
        errors = self._tracking()
        self.assertTrue(any("must start with column-0 '- Criticality" in e for e in errors))

    def test_coded_plan_id_fails(self):
        self._edit("PLANS.md", "| Bot movement fixes & verification | In progress |", "| P-01 Bot movement fixes | In progress |")
        errors = self._tracking()
        self.assertTrue(any("coded plan/audit ID" in e for e in errors))

    def test_two_current_plan_paragraphs_fail(self):
        p = self.root / "docs/PLANS.md"
        text = p.read_text(encoding="utf-8")
        start = text.index("## Current plan\n")
        first_end = text.index("\n\n", text.index("\n\n", start) + 2)
        p.write_text(text[:first_end] + "\n\nSecond paragraph.\n" + text[first_end:], encoding="utf-8")
        errors = self._tracking()
        self.assertTrue(any("must contain exactly one paragraph" in e for e in errors))

    def test_ledger_split_by_blank_line_fails(self):
        p = self.root / "docs/CHANGELOG_HISTORY.md"
        text = p.read_text(encoding="utf-8")
        # Remove blank line inside the ledger if present then reinsert one after first row.
        text = text.replace("\n\n| 2026-12-17 | `f2f393748`", "\n| 2026-12-17 | `f2f393748`")
        marker = "| 2026-12-14 | `c2dcae73a` |"
        idx = text.index(marker)
        line_end = text.index("\n", idx) + 1
        text = text[:line_end] + "\n" + text[line_end:]
        p.write_text(text, encoding="utf-8")
        errors = self._tracking()
        self.assertTrue(any("blank line splits the commit ledger" in e for e in errors))

    def test_ledger_row_source_category_and_sha_validation(self):
        self._edit("CHANGELOG_HISTORY.md", "| 2026-12-14 | `c2dcae73a` | `TortoiseBots` (initial port from original `tortoisebots` `1fa226756`) |",
                   "| 2026-12-14 | `zzzzzzz` | `TortoiseBots` |")
        self._edit("CHANGELOG_HISTORY.md", "| 2026-12-14 | `399834bc1` | `Local` |",
                   "| 2026-12-14 | `399834bc1` | `BogusCategory` |")
        self._edit("CHANGELOG_HISTORY.md", "| 2026-12-15 | `57020af60` | `Local` |",
                   "| 15/12/2026 | `57020af60` | `Local` |")
        errors = self._tracking(verify_git=True)
        self.assertTrue(any("invalid ledger commit" in e for e in errors))
        self.assertTrue(any("ledger source category must start with" in e for e in errors))
        self.assertTrue(any("invalid ledger date" in e for e in errors))


if __name__ == "__main__":
    unittest.main()
