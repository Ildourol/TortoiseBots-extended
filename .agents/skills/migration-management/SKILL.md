---
name: migration-management
description: Manage TortoiseBots module migrations, preflight staging, immutable manifests and the read-only core migration index contract without editing applied SQL or ledgers.
---

# Migration management and index contract

Rules live in `AGENTS.md` ("Module migrations, snapshot and index contract") and [`docs/developers/vmangos-port.md`](../../../docs/developers/vmangos-port.md). This skill is procedural and read-only by default.

## Host contracts (verify source; do not assume identical)

| Aspect | Active VMaNGOS host (`Ildourol/core`) | Original Turtle host (`tortoise-wow-original-dev`) |
| :--- | :--- | :--- |
| Core discovery | `sql/migrations/*.sql` direct children; CMake configure emits `migrations_list.h` | `AutoUpdater` `Database.AutoUpdate.Path` + configured folders; module folders `modules/<Module>/data/sql/<folder>` |
| Identity | Core `migrations(id)` (ID-only, per database); module `module_migrations(module, filename, applied_at)` (filename only) | `migrations(Id, Name, Module, Hash, AppliedAt)`; identity = module + SHA-1 of raw bytes |
| Ordering | Core missing IDs lexicographic; module scans sorted module dirs, then world→character→realmd→logs, sorted filenames | `SortByName=1` (template) name ascending; otherwise mtime then name; logon→character→world, then modules |
| TortoiseBots | Explicitly skipped in `Master.cpp` `[ModuleSQL]`; `Database.AutoUpdate.Enabled` default 0 | Auto-applied if compiled in `TW_ENABLED_MODULES`/`AllowedModules` and updater enabled |
| Splitting/transactions | Core runner supports `DELIMITER`/`/*!*/`; module scanner does **not**; statement-by-statement autocommit; failure leaves earlier statements applied, no ledger row; retry reruns whole file | No `DELIMITER`; strips `/*!*/`; transaction wrapper (DDL implicitly commits); failure aborts startup |
| Config defaults | `Database.AutoUpdate.Enabled=0`, `Migrations.Enabled=0`, empty dirs | Template and code fallbacks differ for several keys (never delete lines blindly) |

## Procedures

1. **Inspect before editing.** List only direct `data/sql/world/*.sql` and `data/sql/character/*.sql` children; verify names `YYYYMMDDHHMMSS_<world|char>.sql`; capture per-file SHA-256 and never touch `sql/old_migrations`, archives, donor trees or static `PlayerBots/sql` dumps.
2. **Run the read-only policy/manifest check.**
   `python tools/verify_migration_policy.py --core <active-core>`
   - Compares the current 362 module files (321 world + 41 character: 38 baseline plus 3 VMaNGOS forward replacements) against `data/vmangos/manifest.json`; reports **added**, **changed**, **removed** and **renamed** files relative to the immutable baseline; fails on any changed/removed/renamed immutable entry.
   - Added files must match the naming regex, must not collide by 14-digit ID with an existing module file in the **same database stream** (cross-stream world/character ID overlap is allowed by per-database ledgers and is reported), must not contain forbidden module-splitter constructs (`DELIMITER`, `/*!`), and are reported as **draft/unpublished** — never as applied. `--include-drafts` stages explicitly reviewed character drafts only; any world SQL delta is still rejected.
   - It also compares `data/vmangos/baseline.json` aggregate digests and snapshot SHA, and reports core HEAD vs `target_core_baseline` and dirty status separately (drift is reported, not hidden). Snapshot fingerprint mismatch fails.
   - Label the limitation: a manifest proves files did not change since the snapshot, not historical immutability and not that any realm applied them.
3. **Stage character migrations (only when authorized).**
   `python tools/prepare_vmangos_migrations.py --core <active-core> --output <vmangos-test-builds>/staging-<task>`
   - Verifies host tokens; verifies snapshot SHA and manifest/current files; ensures every existing manifest entry is unchanged (edits, renames, deletions, skip-set changes rejected); added SQL is reported/optional (`--include-drafts` to stage only explicitly matched drafts; default stages the audited baseline set).
   - Rejects 14-digit ID collisions with `core/sql/migrations/*_characters.sql`; copies `<id>_char.sql` → `<id>_characters.sql` without executing SQL; writes `register_module_migrations.sql` for `characters.module_migrations` (`module='TortoiseBots'`, `filename='<id>_char.sql'`).
   - By default the generated registration SQL is insert-only into `module_migrations`; legacy cleanup (`DELETE FROM migrations WHERE id IN (...)` for previously misplaced rows) is emitted only with explicit `--cleanup-legacy-migrations`, must be reviewed and backed up, and is never run in a governance/audit task.
   - Never stage into `core` or this repository; output must be a new directory outside both checkouts under the approved test root.
4. **Apply/verify later (requires approval, never in policy/audit work).** Disposable MariaDB only; fresh snapshot + core migrations + staged character migrations + ledger; upgrade copy with existing module tables/ledger; injected-failure retry; verify tables/rows/ownership/GUID mapping, ledger state and absence of extra-migration warnings. Never claim application from Git status, filename or `module_migrations` alone.
5. **Read-only core index interface.** In the active core checkout (currently uncommitted/untracked), `tools/migration_index` is read-only audit metadata, not a competing ledger. Run `python -B tools/migration_index/mi.py check` before relying on it; never inspect `sql/old_migrations`; never hand-edit generated artifacts; never run runtime SQL/real apply; consolidation/edit/rollback requires saved plan, verification evidence and owner exact plan-digest approval. Coordinate cross-repo overlaps with the core integration agent without automatic correction/deletion. Do not create a duplicate full index in Extended.
6. **Snapshot/persistence.** The converted world snapshot already has recruiter NPCs (`95000-95067`), hire quests (`90100`+), module world rows and `tortoise_mercenary_hire`; never replay original module `data/sql/world` SQL on it. Post-snapshot module world files (e.g. `20261215230000_world.sql` `rgddps` rows) are not staged by the current preflight and need a reviewed world staging/rebuild path. Preserve account/character GUID ownership; transfer module-owned registries (`tortoise_bots_hire`, pool, owned, claimed, AH seller) only after exact GUID/account-owner validation and approved backup; rebuild only proven disposable caches.

## Checklist

- [ ] Names/targets valid; baseline manifest unchanged or change explained.
- [ ] Read-only preflight run and exit recorded; drift reported.
- [ ] No applied SQL/ledger/snapshot touched; no SQL executed in governance tasks.
- [ ] Staging outside both checkouts; `module_migrations` uses source `<id>_char.sql`; no implicit cleanup `DELETE`.
- [ ] Future tests: disposable MariaDB fresh/upgrade/retry + effective state + ledger assertions.
- [ ] Evidence/commands/blockers returned.

## Escalate / stop

Stop on changed/removed immutable file, ID collision, malformed skip entries, staging inside a checkout, any request to run registration/cleanup on a live DB, or ambiguous draft/applied status. Record conflict and ask; never repair by deleting/editing ledger rows.
