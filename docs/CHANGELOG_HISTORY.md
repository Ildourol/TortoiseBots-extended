---
id: changelog-history
title: Master Change & Import History
category: developers
summary: Continuous chronological history of TortoiseBots-extended commits, fixes, donor imports, and documentation events.
tags: [changelog, history, imports, donors, timeline]
relates_to:
  - plans
  - audits
  - developers-donor-hierarchy
---

# TortoiseBots-Extended — Master Change & Import History

> **Single master history file:** Every `TortoiseBots-extended` commit, donor import, fix, and tracking event is recorded here in chronological order with its source author/category. Do not create separate history files.
> **Companion masters:** Plans and status live in [PLANS.md](PLANS.md); donor audits and import candidates live in [AUDITS.md](AUDITS.md).
> **Reality rule:** State only observed facts. Distinguish source/doc edits from compile, link, SQL, startup, and in-game verification.

## Overview

| Field | Observed state |
| :--- | :--- |
| Target repository | `Ildourol/TortoiseBots-extended` — `github.com/Ildourol/TortoiseBots-extended` |
| Branch / HEAD | `vmangos-bots` at baseline `7be147628f4aa5a6543456b7fd694719e13c2340` (`7be147628`), observed 2026-12-18; governance revision and administrative tracking commits follow on the same branch (tracking-only commits are exempt from self-recording) |
| Fork range | `origin/main..vmangos-bots`: base `1fa226756` (2026-12-10) → `7be147628` (2026-12-18) = **43 commits** at baseline; `origin/vmangos-bots` = `61e6256ba` (`7be147628` was one local tracking commit ahead at audit start) |
| Current upstream | `origin/main` = `1fa226756` (original TortoiseBots baseline); do not claim live HEAD/upstream equality from recorded fields |
| Last history update | 2026-12-19 — governance policy revision and conflict-register audit recorded |

### Commits by normalized source category

| Source category | Fork commits | Notes |
| :--- | ---: | :--- |
| `Local` (Ildourol fork port, VMaNGOS adaptation, config, build, docs, runtime) | 34 | Includes initial VMaNGOS port from base `1fa226756`; `e4cc50a8e` imports 27 donor SHAs from `ileboi` plus local performance work; later local fixes without donor trailers |
| `comfycraft` (`comfycraft-source-main`) | 5 | Four fixes/data commits with `Donor:` trailers (`c4b5b1328`, `fe5803d9b`, `6dc3f19b3`, `26026e697`) + attribution docs (`2fbd4e51f`) |
| `T-imothy` (`tortoise-wow-T-imothy-playerbots`) | 1 | `628c0908f` adapted from `7c3405b4` |
| `Shyalya` (`twow-playerbots-Shyalya`) | 1 | `bf6a975d1` adapted from `9fa86b4d` |
| `ileboi` (`vmangos-ileboi-playerbots`) | 1 | `8bee85e0b` adapted from `3df725109` (plus 27 donor SHAs imported inside local commit `e4cc50a8e`) |
| **Total** | **42** | All commits authored by `Ildourol` in Git; source category is inferred from bodies, `Donor:` trailers, and prior provenance documentation |

### Donor / reference checkout baseline

| Category (author) | Local checkout alias | Remote / branch | Observed HEAD |
| :--- | :--- | :--- | :--- |
| `TortoiseBots` (original) | `TortoiseBots-original-dev` / `-main` | `gitlab.com/tortoisebots/TortoiseBots` — `dev` / `main` | `1fa226756` / `36ce7ea46` |
| `Thorsten42` | `TortoiseBots-Thorsten42-vmangos` | `github.com/Thorsten42/TortoiseBots` — `vmangos` | `965c087d2` |
| `comfycraft` | `Turtle wow core\comfycraft-source-main` | `github.com/aloofbit/comfycraft-source` — `main` | `a0889b3` |
| `T-imothy` | `Turtle wow core\tortoise-wow-T-imothy-playerbots` | `github.com/T-imothy/tortoise-wow` — `mantech-turtle` | `0fb4d7c3` |
| `Shyalya` | `Turtle wow core\twow-playerbots-Shyalya` | `github.com/Shyalya/tortoise-wow` — `playerbots-integration-gh` | `deada5f3` |
| `ileboi` / `ileboii` | `Turtle wow core\vmangos-ileboi-playerbots` | `github.com/ileboii/core` — `vmangos-ike3-playerbots` | `27fad4e80` |

## Timeline (newest first)

### 2026-12-19 — VMaNGOS-compatible forward replacements for the three skipped character migrations
- **Source:** Local (Ildourol) adaptation of the three baseline-skipped TortoiseBots character migrations for the VMaNGOS characters schema.
- **Changed:** added data/sql/character/20261219165500_char.sql (pool-bot appearance repair using VMaNGOS skin/face/hair_style/hair_color/facial_hair columns instead of original-host playerBytes/playerBytes2), 20261219165600_char.sql (non-hunter pet-spell 6666/6667 cleanup scoped to TortoiseBots-managed characters), and 20261219165700_char.sql (remove stale TortoiseBots rows from characters.module_migrations that do not match a current character SQL file; never touches core migrations). Refreshed data/vmangos/baseline.json character digest and appended three manifest entries (362 total); updated 	ools/test_verify_migration_policy.py expected manifest count and .agents/skills/migration-management/SKILL.md baseline file count.
- **Original skips retained:** 20260916090000_char.sql, 20261018120000_char.sql, 20261108120000_char.sql remain immutable/skipped in the baseline manifest; they are replaced by forward migrations rather than edited.
- **Verification:** disposable MariaDB schema test proved the three files: bad pool-bot appearance wrapped into range, real-player and good rows untouched, non-hunter pool-bot pet spells removed, hunter pet spells kept, stale TortoiseBots ledger row deleted while other-module rows kept; re-run no-op verified for appearance/spell/ledger statements. Repack characters database applied and registered (characters.module_migrations TortoiseBots 38 rows, characters.migrations no extra/misplaced rows; non-hunter pet-spell rows 0; weird pool-bot appearance rows 0); backup Server/database/backups/pre-vmangos-forward-20261219/characters.sql. Policy check (362 manifest entries, 0 added/changed/removed/renamed), preflight (38 character migrations staged), 14 migration-policy tests and 16 port tests pass. Not run: rebuild/runtime (SQL + metadata only; no C++ changes).

### 2026-12-19 — Governance, migration integrity and host compatibility policy revision
- **Source:** local `Ildourol` governance work; read-only DeepSeek baseline and review audits (15 workers + lead).
- **Scope:** root `AGENTS.md` policy revision; aligned `CONTRIBUTING.md`, `AGENTIC_GUIDELINES.md`, `README.md`, `docs/developers/{architecture,donor-hierarchy,host-api,vmangos-port,vmangos-port-issue}.md`, `docs/server/install.md`; six skills and six agent definitions under `.agents/`; immutable `data/vmangos/manifest.json` (359 entries); hardened `tools/prepare_vmangos_migrations.py`/`tools/test_vmangos_port.py`; new `tools/verify_migration_policy.py`/`tools/verify_policy_docs.py` and negative-fixture tests; updated `tools/verify_penqle_host_contract.sh`, `tools/verify_all.sh`, `tools/verify_action_trigger_wiring.py` (Windows path separator) and `tools/test_bot_revive_door_wiring.py`; master conflict register/plan updates.
- **Landed commits:** `e927b5d7f` — `docs(agents): revise governance, host and migration policy`; `99b87ef9a` — `build(verify): harden migration preflight and policy checks`. Independent review findings were fixed before commit.
- **Verification (source/doc only):** OKF 65 nodes; policy/tracking; migration-policy manifest (359 entries, 0 changed/removed/renamed, snapshot SHA match, core baseline drift reported); preflight (35 character migrations staged, 3 skipped, drift reported); 21 policy-doc, 14 migration-policy and 16 port unit tests; host contract active-vmangos and original layouts pass (wrong layout/missing core fail closed); wiring `live-missing=0 dead-tree=9`; 359 module SQL files SHA-256 unchanged. Not run: builds, SQL execution, runtime/in-game, Docker/live actions.
- **Note:** this governance entry is tracked once; the administrative tracking commit that records `e927b5d7f`/`99b87ef9a` is exempt from self-recording.

### 2026-12-18 — AhBot and Pathfinding safety fixes

- **Source:** local `Ildourol` commits `00d99af2b`, `f98fa47da` (#497), `61e6256ba` (#373).
- **Landed:** AhBot post-buyout/mail UAF and null item-proto guard (`00d99af2b`), direct AuctionHouse map-scan locking guards (`f98fa47da`), and direct MoveMap navmesh/query read guards (`61e6256ba`). Implementation committed; no compile/link/test/runtime verification recorded yet.

### 2026-12-17 — Backfill tracking criticality

- Local documentation update. Backfilled provisional Criticality ratings in PLANS.md and AUDITS.md and documented rating maintenance in AGENTS.md. Verified ratings through the Master Changelog sync.

### 2026-12-17 — Tracking revamp backfill (documentation only)
- **Source:** local documentation work; read-only DeepSeek baseline audits.
- **Changed:** recreated `docs/PLANS.md`, `docs/CHANGELOG_HISTORY.md`, and added `docs/AUDITS.md`; documented all 33 fork commits, donor categories, provenance markers, open TODOs, licensing status, and pending plans. Updated `docs/manifest.yaml`, `docs/README.md`, and `AGENTS.md` tracking rules. No component source, SQL, config, or build output changed.

### 2026-12-16 — Armory query schema alignment and bot runtime fixes
- **`fe7ffdd6e`** — `Align dashboard armory queries with vMaNGOS schemas` (local `Ildourol`). Files: `tools/observability/internal/armory/{armory,auctions,details,gear,guildorders,lineage}.go`. No dedicated historical verification record existed before this history revamp.
- **`0610ec79c`** — `Fix vMaNGOS bot movement, spells and account queries` (local `Ildourol`). 14 files including `PlayerbotAI.*`, `PlayerbotAISpells.cpp`, `PlayerbotFactory.cpp`, `TravelMgr.cpp`, `MovementActions.cpp`, `MountValues.cpp`, `commands/Pool.cpp`, runtime AH/hire/random-bot files. No dedicated historical verification record existed before this history revamp.
- **`1670108e1`** — `docs(readme): add fork intro and current continuation summary` (local docs; `README.md`).
- **`dff6e542f`** — `config(playerbot): set default MinRandomBots=1000 and MaxRandomBots=1200` (local config; `ai/playerbot/aiplayerbot.conf.dist.in`).
- **`f5cfaa429`** — `docs: record Stage 2 database cleanup and pacing in PLANS and CHANGELOG_HISTORY` (local docs).
- **`f5e1ac12d`** — `fix(playerbot): serialize PlayerbotFactory orphan cleanup and guard mail/auction` (local fix). Wrapped duplicate-slot and orphan `item_instance` cleanup in `CharacterDatabase.BeginTransaction(guid)` / `CommitTransaction()` under `TORTOISEBOTS_VMANGOS_HOST`; added `LEFT JOIN mail_items` / `LEFT JOIN auction` guards.
- **`dbe067feb`** — `config(playerbot): cap startup bot login burst to 10/sec in conf.dist` (local config). `RandomBotUpdateInterval` `500` → `1000`, `RandomBotsMaxLoginsPerInterval` `30` → `10`.
- **`f7618fd15`** — `docs: require focused commits and record donor provenance` (local docs; `AGENTS.md`, `docs/CHANGELOG_HISTORY.md`).
- **`b02f752e4`** — `docs: record the solo realm audit and movement fixes` (local docs).
- **`0c08acdcd`** — `fix(config): default module logging to basic` (local config/host docs). Template, runtime fallback, and docs align on log level 1 (Basic).
- **`b88d306c8`** — `fix(guild-orders): reject unknown order types` (local fix; `runtime/GuildOrderSearchPolicy.h`). Preserves Farm/Buy/Craft/Enchant rules; returns false otherwise. Earlier docs recorded the MSVC C4715 warning absent in the Release x64 link and version check passed.
- **`bf6a975d1`** — `fix(travel): match the flight master to the taxi departure` (adapted from Shyalya `9fa86b4d`). Selects an interactable flight master serving the planned departure node; preserves fare handling/options.
- **`8bee85e0b`** — `fix(movement): stabilize the combat chase angle` (adapted from ileboi `3df725109`). Uses target-relative angle and reuses it during same-target chase at same requested distance; preserves timing/chase overrides.
- **`628c0908f`** — `fix(movement): preserve coordinates when navmesh lookup fails` (adapted from T-imothy `7c3405b4`). Preserves requested position on missing/failed navmesh lookup; keeps successful ground filters and coordinate mapping.

**Verification recorded for this batch (from pre-revamp history):** read-only VMaNGOS migration preflight matched source and converted world fingerprints; seven port contract tests passed; integrated VMaNGOS Release x64 build compiled and linked with static TortoiseBots + 17 other static modules; both deployed binaries passed CLI smoke checks. Existing missing-return warning in `runtime/GuildOrderSearchPolicy.h:118` was reported; no live database or in-game behavior was exercised.

### 2026-12-15 — ComfyCraft audit fixes and supporting changes
- **`c4b5b1328`** — `fix(movement): guard Warrior Charge spline against movement overrides` (donor `comfycraft-source-main dbba0e7e657e11891a33fcd711b1d7519b9c7bae`, AGPL-3.0). Added `PlayerbotAI::IsCharging()` and guarded `MoveTo2`, `Follow`, `ChaseTo`.
- **`fe5803d9b`** — `fix(spells): narrow per-effect immunity check to single-target damage/DoTs` (donor `comfycraft-source-main 4ef215be823f93589d5a2b5ac6490891f30e5e22`). Added `IsAreaOrChainSpell()` and narrowed new per-effect `IsImmuneToSpellEffect` check; skipped purely self-targeted caster effects; honored `effectMask`.
- **`6dc3f19b3`** — `fix(gear): reject ARMOR_MISC items with weapon inventory slots` (donor `comfycraft-source-main f96226e`). Applied in candidate/equip/cache paths such as item `7009`.
- **`26026e697`** — `fix(sql): add default Warrior and Rogue ranged DPS weightscales` (donor `comfycraft-source-main dbba0e7e...`). Added idempotent `data/sql/world/20261215230000_world.sql` for `rgddps` values; updated world digest in `data/vmangos/baseline.json`.
- **`2fbd4e51f`** — `docs: record ComfyCraft audit fixes and donor attributions` (`docs/CHANGELOG_HISTORY.md`, `docs/PLANS.md`, `docs/developers/licensing-audit.md`).
- **`aa9882a78`** — `fix(ai): qualify RtiTargetValue::Calculate() in CalculateFocus to prevent stack overflow` (`ai/playerbot/strategy/values/RtiTargetValue.h`); prevents recursive derived override dispatch.
- **`67b2b1a53`** — `fix(cmake): isolate mod_tortoisebots static target from shared modules` (`TortoiseBots.cmake`, `docs/PLANS.md`).
- **`c17d7661f`** — `fix(vmangos): register staged character migrations in module_migrations ledger` (`tools/prepare_vmangos_migrations.py`, `docs/developers/vmangos-port.md`, `AGENTS.md`, history docs). Emits `register_module_migrations.sql` for 35 staged character migrations.
- **`57020af60`** — `feat: emit OnBotLogin and OnBotLogout ScriptMgr hooks for module integration` (`runtime/BotManager.cpp`, changelog docs).
- **`cca0ad501`** — `docs: add unified PLANS.md tracker and update manifest` (superseded by the 2026-12-17 tracking revamp).
- **`b404b9ab5`** — `docs(agents): enforce vmangos-test-builds as exclusive test build root` (`AGENTS.md`).

### 2026-12-14 — Initial Turtle VMaNGOS port, SQL adaptation, runtime overhaul
- **`c2dcae73a`** — `feat(vmangos-port): port TortoiseBots Extended to Turtle VMaNGOS core` (local; base `1fa226756`). Initial port changing 164 files (+1538 / -388) from original TortoiseBots baseline to VMaNGOS host; introduced host compatibility boundary (`host/*`), migration preflight/tests, and docs.
- **`399834bc1`** — `Update TortoiseBots for VMaNGOS core and enable playerbots by default` (local; `PlayerbotAIConfig.cpp`, `aiplayerbot.conf.dist.in`, SQL adaptations across runtime/commands, docs).
- **`6c8dcba19`** — `Fix VMaNGOS SQL column names in runtime and playerbot queries` (`TORTOISEBOTS_VMANGOS_HOST` column mappings across 8 files).
- **`9f72b2d28`** — `Add WorkerPool/TravelWorkers conf options and thread-safety locks` (`PlayerbotAIConfig`, `BotManager`, `TravelMgr`, `ObservabilityEmitter`, `aiplayerbot.conf.dist.in`).
- **`43792cce6`** — `fix(vmangos-port): align remaining SQL columns and namespace BG paths` (`runtime/CoreSqlColumns.h`, BG path namespace, guild/order/AH SQL branches).
- **`e4cc50a8e`** — `Port PlayerbotAI features, runtime optimizations, and changelog history` (local `Ildourol`; 67 files, +1312 / -495). Imported 27 donor SHAs attributed to `ileboi` (`vmangos-ileboi-playerbots`) in earlier history: crash/freeze/gameplay fixes (`a154fc5c6`, `1819fbcd8`, `37284a538`, `64a3f2199`, `5435edf66`, `fa0d02b83`, `bca6638ed`, `5d6e79803`, `bebe8b282`, `e4d01b08b`, `9eedca13c`, `711f7a27b`, `868cc9977`), tactical features (`c0da8fce8`, `36447aafa`, `abdb3bf8e`), batch-2 fixes (`85f03fed4`, `697c48d30`/`edc0c0223`, `c37c7481f`/`ab9ea2373`, `3ee50db95`/`98b2651c9`/`9ade32e10`, `21a264cc2`, `6012fa7e7`/`e52e28a45`), plus local performance/multithreading work (engine/context zero-allocation, cache locks, spatial pre-pass, travel tuning).

## Complete fork commit ledger (`origin/main..vmangos-bots`)

| Date | Commit | Source category | Subject |
| :--- | :--- | :--- | :--- |
| 2026-12-14 | `c2dcae73a` | `TortoiseBots` (initial port from original `tortoisebots` `1fa226756`) | feat(vmangos-port): port TortoiseBots Extended to Turtle VMaNGOS core |
| 2026-12-14 | `399834bc1` | `Local` | Update TortoiseBots for VMaNGOS core and enable playerbots by default |
| 2026-12-14 | `6c8dcba19` | `Local` | Fix VMaNGOS SQL column names in runtime and playerbot queries |
| 2026-12-14 | `9f72b2d28` | `Local` | Add WorkerPool/TravelWorkers conf options and thread-safety locks |
| 2026-12-14 | `43792cce6` | `Local` | fix(vmangos-port): align remaining SQL columns and namespace BG paths |
| 2026-12-14 | `e4cc50a8e` | `ileboi` (imports 27 SHAs + local perf) | Port PlayerbotAI features, runtime optimizations, and changelog history |
| 2026-12-15 | `57020af60` | `Local` | feat: emit OnBotLogin and OnBotLogout ScriptMgr hooks for module integration |
| 2026-12-15 | `c17d7661f` | `Local` | fix(vmangos): register staged character migrations in module_migrations ledger |
| 2026-12-15 | `aa9882a78` | `Local` | fix(ai): qualify RtiTargetValue::Calculate() in CalculateFocus to prevent stack overflow |
| 2026-12-15 | `b404b9ab5` | `Local` | docs(agents): enforce vmangos-test-builds as exclusive test build root |
| 2026-12-15 | `cca0ad501` | `Local` | docs: add unified PLANS.md tracker and update manifest |
| 2026-12-15 | `67b2b1a53` | `Local` | fix(cmake): isolate mod_tortoisebots static target from shared modules |
| 2026-12-15 | `c4b5b1328` | `comfycraft` | fix(movement): guard Warrior Charge spline against movement overrides |
| 2026-12-15 | `fe5803d9b` | `comfycraft` | fix(spells): narrow per-effect immunity check to single-target damage/DoTs |
| 2026-12-15 | `6dc3f19b3` | `comfycraft` | fix(gear): reject ARMOR_MISC items with weapon inventory slots |
| 2026-12-15 | `26026e697` | `comfycraft` | fix(sql): add default Warrior and Rogue ranged DPS weightscales |
| 2026-12-15 | `2fbd4e51f` | `comfycraft` | docs: record ComfyCraft audit fixes and donor attributions |
| 2026-12-16 | `90c371b68` | `Local` | fix(bots): BotWorkerPool safety, leak fixes, mail DB transactions, and Auto Shot guard |
| 2026-12-16 | `c0f7fc690` | `Local` | build(cmake): remove duplicate BotCommandContext.cpp and stale include paths (M8) |
| 2026-12-16 | `628c0908f` | `T-imothy` | fix(movement): preserve coordinates when navmesh lookup fails |
| 2026-12-16 | `8bee85e0b` | `ileboi` | fix(movement): stabilize the combat chase angle |
| 2026-12-16 | `bf6a975d1` | `Shyalya` | fix(travel): match the flight master to the taxi departure |
| 2026-12-16 | `b88d306c8` | `Local` | fix(guild-orders): reject unknown order types |
| 2026-12-16 | `b02f752e4` | `Local` | docs: record the solo realm audit and movement fixes |
| 2026-12-16 | `0c08acdcd` | `Local` | fix(config): default module logging to basic |
| 2026-12-16 | `f7618fd15` | `Local` | docs: require focused commits and record donor provenance |
| 2026-12-16 | `dbe067feb` | `Local` | config(playerbot): cap startup bot login burst to 10/sec in conf.dist |
| 2026-12-16 | `f5e1ac12d` | `Local` | fix(playerbot): serialize PlayerbotFactory orphan cleanup and guard mail/auction |
| 2026-12-16 | `f5cfaa429` | `Local` | docs: record Stage 2 database cleanup and pacing in PLANS and CHANGELOG_HISTORY |
| 2026-12-16 | `dff6e542f` | `Local` | config(playerbot): set default MinRandomBots=1000 and MaxRandomBots=1200 |
| 2026-12-16 | `1670108e1` | `Local` | docs(readme): add fork intro and current continuation summary |
| 2026-12-16 | `0610ec79c` | `Local` | Fix vMaNGOS bot movement, spells and account queries |
| 2026-12-16 | `fe7ffdd6e` | `Local` | Align dashboard armory queries with vMaNGOS schemas |
| 2026-12-17 | `d6a15c5dd` | Local | docs: consolidate plans, audits, and history masters |
| 2026-12-17 | `f2f393748` | `Local` | docs: update Layout Lock trackers and automatic doc-update rules |
| 2026-12-17 | `13ab2e970` | `Local` | docs: enforce strict 1:1 commit-by-commit rule in AGENTS.md |
| 2026-12-17 | `a8814d57f` | `Local` | docs: add Criticality column to plans and audits |
| 2026-12-17 | `717b8c1d1` | `Local` | docs: document Criticality column schema in AGENTS.md |
| 2026-12-17 | `ebca2387c` | `Local` | docs: backfill tracking criticality |
| 2026-12-18 | `00d99af2b` | `Local` | AhBot: fix post-buyout/mail UAFs and null item proto guard (#497) |
| 2026-12-18 | `f98fa47da` | `Local` | AhBot: guard direct AuctionHouse map scans (#497) |
| 2026-12-18 | `61e6256ba` | `Local` | Pathfinding: guard direct MoveMap navmesh/query calls (#373) |
| 2026-12-19 | `e927b5d7f` | `Local` | docs(agents): revise governance, host and migration policy |
| 2026-12-19 | `99b87ef9a` | `Local` | build(verify): harden migration preflight and policy checks |

## Verification summary (observed records only)

- **2026-12-16 movement/responsive fixes:** prior docs record VMaNGOS migration preflight, seven port contract tests passing, integrated VMaNGOS Release x64 build of `mangosd` + `realmd` compiled/linked with static TortoiseBots and 17 other static modules, and CLI smoke checks. No live database or in-game behaviour was exercised; `runtime/GuildOrderSearchPolicy.h:118` missing-return warning existed in that build.
- **2026-12-16 Stage 2 / pacing:** prior docs record `git diff --check` passed and out-of-tree Release build (`mangosd.exe`, `realmd.exe`) succeeded in `vmangos-test-builds/build-tortoisebots`.
- **2026-12-16 build isolation / ComfyCraft**: earlier docs record wiring checks for Charge guard and CMake isolation; detailed per-commit build logs are not stored here.
- **2026-12-17 tracking revamp:** docs-only change; verification limited to OKF/document validation and `git diff --check` (run at completion). No component code built or executed for this change.
- **2026-12-18 AhBot/pathfinding safety fixes:** implementation committed only; no compile, link, test, or runtime verification recorded for `00d99af2b`, `f98fa47da`, `61e6256ba`.
- **2026-12-19 governance revision (`e927b5d7f`, `99b87ef9a`):** source/doc-only verification: OKF 65 nodes; `verify_policy_docs.py`; `verify_migration_policy.py --core` (359 manifest entries, 0 changed/removed/renamed, 10 cross-stream overlaps, snapshot SHA match, core HEAD `2ae216115` dirty differs from baseline `f75436b16` reported); preflight 35 staged/3 skipped; 21 policy-doc + 14 migration-policy + 16 port tests pass; host contract active and original layouts pass, wrong layout/missing `--core` fail closed; wiring `live-missing=0 dead-tree=9`; 359 module SQL files SHA-256 unchanged. Not run: builds, SQL, runtime/in-game, Docker/live actions; full `verify_all.sh` still stops at pre-existing config-default drifts and unrelated baseline Python units.

## How to update this file

1. After each commit in `TortoiseBots-extended`, append a dated entry under `## Timeline` and add a row to the commit ledger with the normalized source category and donor SHA when applicable.
2. If a change implements an audit finding, link the audit ID from [AUDITS.md](AUDITS.md) and update its candidate status.
3. If the commit changes a plan stage, update [PLANS.md](PLANS.md).
4. For donor audits or import scans, append to [AUDITS.md](AUDITS.md); commit landing entries belong here.
