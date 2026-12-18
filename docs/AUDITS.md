---
id: audits
title: Master Audits & Import Findings
category: developers
summary: Continuous master audit file for TortoiseBots-extended donor audits, provenance scans, import candidates, and pending verification.
tags: [audits, donors, provenance, imports, tracking]
relates_to:
  - plans
  - changelog-history
  - developers-donor-hierarchy
  - developers-licensing-audit
---

# TortoiseBots-Extended — Master Audits & Import Findings

> **Single master file:** Every donor audit, cross-core review, provenance scan, licensing review, and import-candidate list for `TortoiseBots-extended` is maintained here. Do not create separate audit `.md` files.
> **Companion masters:** Active and completed plans live in [PLANS.md](PLANS.md). Landed commits and history live in [CHANGELOG_HISTORY.md](CHANGELOG_HISTORY.md). Licensing detail remains in [the licensing audit](developers/licensing-audit.md).
> **Workflow rule:** An audit is read-only unless the maintainer authorizes implementation. Record candidates with status `candidate`, `prepared`, `landed`, `covered`, `pending`, `deferred`, or `excluded`, with file/commit evidence. When a candidate lands, update both this file and `CHANGELOG_HISTORY.md`.
> **Reality rule:** Never invent counts, dispositions, or verification. Separate source review from compile/link, SQL, startup, and in-game evidence.

## Current audit

The donor review identified three movement fixes that landed and still need in-game verification. ComfyCraft fixes and the baseline provenance scan are recorded. Open findings cover stable approach points, transport stop coordinates, AI value-cache ownership, and donor licensing and release gates. The 2026-12-18 AhBot auction map/pointer guards (#497) and Pathfinding navmesh/query guards (#373) are committed but have no compile/test/runtime verification or dedicated audit record yet.

## Overview

| Field | Observed state |
| :--- | :--- |
| Last audit update | 2026-12-18 |
| Baseline | `TortoiseBots-extended` `vmangos-bots` at `61e6256ba`; fork base `1fa226756`; 42 commits |
| Registered audits | 5 |
| Landed audit-driven fixes | ComfyCraft four fixes (`c4b5b1328`, `fe5803d9b`, `6dc3f19b3`, `26026e697`); movement fixes from `T-imothy`/`Shyalya`/`ileboi` (`628c0908f`, `bf6a975d1`, `8bee85e0b`) |
| Open import/verification candidates | Stable approach point (`T-imothy b68dddd3`); stop coordinates aboard moving transport (`ileboi 3df725109`); AI value-cache ownership review; in-game movement verification; licensing release gate; compile/test/runtime verification of AhBot map/UAF guards (#497) and Pathfinding navmesh/query guards (#373) |
| Fast source-scan baseline | 2,191 files scanned across `ai/`, `runtime/`, `host/`, `commands/`, `behavior/`, `conf/`, `data/sql/` — see the TortoiseBots baseline provenance scan |

### Source categorization

Audits group findings by the normalized repository author/owner (from remote and branch), with checkout folder aliases recorded alongside. Examples: `T-imothy` (`tortoise-wow-T-imothy-playerbots`), `Shyalya` (`twow-playerbots-Shyalya`), `ileboi`/`ileboii` (`vmangos-ileboi-playerbots`), `comfycraft` (`comfycraft-source-main`), `tortoisebots` original (`TortoiseBots-original-dev`/`-main`), `Thorsten42` (`TortoiseBots-Thorsten42-vmangos`), `mod-playerbots` (external donor pins), `jrad7` (`mod-dungeon-clear`), `NathanHandley` (`mod-ah-bot-plus`).

## Source repository index (observed 2026-12-17)

| Category | Local checkout / source | Remote / branch | Observed HEAD / date | Role |
| :--- | :--- | :--- | :--- | :--- |
| `Ildourol` (target) | `TortoiseBots-extended` | `github.com/Ildourol/TortoiseBots-extended` — `vmangos-bots` | `61e6256ba` — 2026-12-18 | Active target |
| `tortoisebots` (original) | `TortoiseBots-original-dev`, `TortoiseBots-original-main` | `gitlab.com/tortoisebots/TortoiseBots` — `dev` / `main` | `1fa226756` / `36ce7ea46` — 2026-12-10, clean | Read-only original baseline |
| `Thorsten42` | `TortoiseBots-Thorsten42-vmangos` | `github.com/Thorsten42/TortoiseBots` — `vmangos` | `965c087d2` — 2026-12-11, clean | Reference fork |
| `comfycraft` | `Turtle wow core\comfycraft-source-main` | `github.com/aloofbit/comfycraft-source` — `main` | `a0889b3` — 2026-12-09, clean | Donor, AGPL-3.0 |
| `T-imothy` | `Turtle wow core\tortoise-wow-T-imothy-playerbots` | `github.com/T-imothy/tortoise-wow` — `mantech-turtle` | `0fb4d7c3` — 2026-09-25, clean | Donor (playerbots/code/data) |
| `Shyalya` | `Turtle wow core\twow-playerbots-Shyalya` | `github.com/Shyalya/tortoise-wow` — `playerbots-integration-gh` | `deada5f3` — 2026-09-11, clean (3 behind remote) | Baseline/donor (code/data) |
| `ileboi` / `ileboii` | `Turtle wow core\vmangos-ileboi-playerbots` | `github.com/ileboii/core` — `vmangos-ike3-playerbots` | `27fad4e80` — 2026-10-23, clean (16 behind remote) | Donor (bot runtime patterns) |
| `mod-playerbots` | External primary mature-behavior donor | `mod-playerbots/mod-playerbots` — pins `5397110`, `79bd4281`, `b949b50`, `b6696bdb`, `ed54b459` | pins recorded in code/docs | Code/behavior/data donor |
| `jrad7` | `mod-dungeon-clear` (external donor) | `jrad7/mod-dungeon-clear` — `da0bdfbc` | recorded in headers | Policy/behavior donor |
| `NathanHandley` | `mod-ah-bot-plus` (external donor) | `NathanHandley/mod-ah-bot-plus` — `f6858329` | recorded in headers | Auction-house bot donor |
| `pjerra` / `turtle-agent` | `Turtle wow modules\turtle-agent` | `github.com/pjerra/turtle-agent` — `main` | `c046e64e` — 2026-11-25, clean | Plan-export generator for dungeon SQL |
| `cmangos` / `mangoszero` | Compatibility references (no local checkout in bots folder) | `cmangos/playerbots@c33dfac`, `cmangos/mangos-classic@9b682be`, `mangoszero/server@1817ae1` | licensing matrix pins | Upstream behavior references |

## Audit tracker

| Audit | Date | Status | Progress | Port / Source | Scope | Linked commits | Outcome | Criticality |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | --- |
| PlayerBots donor audit (T-imothy, Shyalya, ileboi) | 2026-12-16 | In progress | 60% | T-imothy / Shyalya / ileboi | PlayerBots donor source review (three reviews) | 628c0908f, bf6a975d1, 8bee85e0b | Three movement fixes landed (628c0908f, bf6a975d1, 8bee85e0b); pending proposals remain under PlayerBots donor follow-ups; in-game verification pending. | Medium |
| ComfyCraft audit fixes | 2026-12-15 | Complete | 100% | comfycraft | ComfyCraft audit fixes | c4b5b1328, fe5803d9b, 6dc3f19b3, 26026e697, 2fbd4e51f | Four fixes landed + attribution doc commit (2fbd4e51f); urgent-heal wand stop verified already covered. | Medium |
| Donor licensing & release-gate audit | 2026-12-15 (baseline main 0774a3e) | Open | 0% | Multiple | Licensing/compliance audit | — | Unresolved grants and five unchecked release-gate items remain in [licensing audit](developers/licensing-audit.md). | Medium |
| AhBot auction map & Pathfinding navmesh safety fixes | 2026-12-18 | Needs verification | 100% | Local | AhBot AuctionHouse map locking/UAF guards and MoveMap navmesh/query read guards (#497, #373) | 00d99af2b, f98fa47da, 61e6256ba | Fixes committed; compile/link, tests, runtime and in-game verification pending. | High |
| TortoiseBots baseline provenance scan | 2026-12-17 | Complete | 100% | Local | Baseline provenance & tracking scan | fe7ffdd6e, d6a15c5dd | Source markers, TODOs, donor gaps, table counts, and checkout drift captured below; no code changed. | Low |

## ComfyCraft audit fixes

| Fork commit | Fix | Donor | Status |
| :--- | :--- | :--- | :--- |
| `c4b5b1328` | `PlayerbotAI::IsCharging()` guard for Warrior Charge spline across `MoveTo2`, `Follow`, `ChaseTo` | `comfycraft-source-main dbba0e7e657e11891a33fcd711b1d7519b9c7bae` | Landed; movement wiring test reported in earlier docs |
| `fe5803d9b` | Narrow per-effect immunity check to single-target harmful direct-damage/DoT spells | `comfycraft-source-main 4ef215be823f93589d5a2b5ac6490891f30e5e22` | Landed |
| `6dc3f19b3` | Reject `ARMOR_MISC` items with weapon inventory slots in candidate/equip/cache paths | `comfycraft-source-main f96226e` | Landed |
| `26026e697` | World migration `data/sql/world/20261215230000_world.sql` adds Warrior/Rogue `rgddps` defaults | `comfycraft-source-main dbba0e7e657e11891a33fcd711b1d7519b9c7bae` | Landed; world digest updated; standalone realm SQL application remains operational follow-up |
| `2fbd4e51f` | Docs: record ComfyCraft attributions | same donors | Landed |

Evaluated and already covered before adding code: urgent heal wand stop via `WandPolicy.h` (`HealerWandAllowed`, `StopWandAction`, `ShootSleepMs`) and `PriestStrategy` critical-heal ordering.

## PlayerBots donor audit (T-imothy, Shyalya, ileboi)

### Donor snapshots

| Reviewer label | Donor checkout | Observed HEAD | Module boundary |
| :--- | :--- | :--- | :--- |
| Agy1 | `tortoise-wow-T-imothy-playerbots` (`T-imothy`) | `0fb4d7c38d82c738bfc92ce75188d37e36632cc9` | `modules/mod-playerbots` |
| Agy2 | `twow-playerbots-Shyalya` (`Shyalya`) | `deada5f33018d2bbddf21d07601e89c5469a5dcd` | `modules/mod-playerbots` |
| Agy3 | `vmangos-ileboi-playerbots` (`ileboi`) | `27fad4e8088993bf925ed69b300255a5656302d5` | `src/game/PlayerBots` |

Target baseline recorded at audit time: `vmangos-bots` `c0f7fc690` plus working tree (current HEAD at 2026-12-17 is `d6a15c5dd`).

### Landed movement fixes

| Source / donor commit | Fork commit | Behaviour | Evidence / remaining check |
| :--- | :--- | :--- | :--- |
| `T-imothy 7c3405b4` | `628c0908f` | Preserve requested position when navmesh lookup fails / nearest point unavailable; keep successful ground filter and coordinate mapping | Source adapted; part of responsive movement batch. Earlier docs record preflight + 7 port contract tests + VMaNGOS Release x64 link + CLI smoke; in-game pending. |
| `Shyalya 9fa86b4d` | `bf6a975d1` | Taxi handoff selects an interactable flight master serving the planned departure node | Source adapted; keep fare handling and existing taxi options; in-game pending. |
| `ileboi 3df725109` | `8bee85e0b` | Combat reach actions use target-relative angle and reuse during same-target chase at same requested distance | Source adapted; preserve timing/chase overrides; verify angle convention at `ReachTargetActions.h:448,1069`. |

The historical 2026-12-14 import commit `e4cc50a8e` also records 27 ileboi donor SHAs across crash, freeze, gameplay, and class/battleground fixes; see [CHANGELOG_HISTORY.md](CHANGELOG_HISTORY.md).

### Pending candidates and verification items

| Candidate | Source | Target evidence / acceptance | Status |
| :--- | :--- | :--- | :--- |
| Stable approach point for stationary NPCs/objects | `T-imothy b68dddd3` | Reuse stable travel offset when it respects interaction range; compare path rebuilds and time to interaction; preserve moving-target pursuit and prompt recompute | Pending (`PlayerBots donor follow-ups`); not committed |
| Stop coordinates aboard moving transport | `ileboi 3df725109` | Confirm stop-packet coordinate convention on both hosts and reproduce desync before changing `PlayerbotAI::StopMoving`; test boats/zeppelins and land; preserve immediate stop/commands | Verify first; pending |
| AI value-cache ownership review | `T-imothy 7c3405b4` | Trace `ClearExpiredValues()` callers in `runtime/PlayerbotRuntimeFacade.cpp:297` and spatial prewarm batch joins; source review only; preserve freshness, cadence, parallelism | Source-review follow-up; pending |
| In-game verification of AI movement fixes | Local implementation | Verify navmesh failure guard, taxi departure selection, and same-target pursuit independently; compare time to first movement/melee, jitter, retargeting; keep charge/swim/pack/facing behavior | Pending; no live DB/in-game recorded |

## Donor licensing & release-gate audit summary

The full matrix lives in [developers/licensing-audit.md](developers/licensing-audit.md). Observed status: **Open**; baseline reviewed `main` at `0774a3e10c5529b315cd7f55306ebeadd94c0f58` (not present in the current clone's object database).

- **Recorded unresolved items:** `cmangos/playerbots@c33dfac` (no root LICENSE/COPYING found at pinned tree), `mod-playerbots@b6696bdb` data-only headerless `ai_playerbot_texts.sql`, `Shyalya/tortoise-wow@05ba90b2` headerless weightscales, `T-imothy/tortoise-wow@0fb4d7c` headerless named-location data (owner approved shipping 2026-10-13, still marked unresolved in audit).
- **Release gate:** all five checklist items remain open (per-file donor map, effective license expression, notice preservation, unresolved grant resolution, `NOTICE.md`/README/artifact reconciliation), plus legal review recommendation.
- **Observed inconsistency:** `b6696bdb` is labelled "data only" in the licensing matrix but is also cited as a behavior donor in `ai/playerbot/CombatSpreadPolicy.h:4` and `ai/playerbot/policy/gear/SpecWeaponPolicy.h:8`.

## TortoiseBots baseline provenance scan (2026-12-17)

### Scope scanned (read-only)

| Area | Files |
| :--- | ---: |
| `ai/` | 1,442 |
| `runtime/` | 299 |
| `host/` | 54 |
| `commands/` | 29 |
| `behavior/` | 7 |
| `conf/` | 1 |
| `data/sql/` (`world` 321, `character` 38) | 359 |
| **Total** | **2,191** |

### Observed provenance clusters

| Cluster | Evidence | Status |
| :--- | :--- | :--- |
| `mod-playerbots` forward-ported code | 98 files header `Forward-ported from mod-playerbots`; 56 carry `Source:` lines (30 paired `mod-playerbots@5397110` + `Shyalya@1f9497e`; 26 `mod-playerbots@5397110` only); 42 headers have no Source line; 56 files + 98 headers include GPL-2.0-or-later / mod-playerbots notices | Landed; provenance gaps to map |
| `mod-playerbots` policy/behavior pins | 26 lines/26 files cite `79bd428`/`79bd4281`; `b6696bdb` in `CombatSpreadPolicy.h:4` and `SpecWeaponPolicy.h:8`; `ed54b459` in `TankAddPickupPolicy.h:5`; many files say "modern donor" without a SHA | Landed; pin inconsistencies open |
| `Shyalya` baseline and precedent | 30 strategy files paired with `Shyalya@1f9497e`; `Shyalya` in 36 lines/35 files; `shyalya-tortoise-wow@05ba90b2` data header in `data/sql/world/20260916090001_world.sql`; Shyalya precedent notes in `ActionFailureBackoff.h:9-10`, `PlayerbotAIConfig.cpp:807`, `ai/botpch.h:69`, `BattleGroundTactics.cpp:2158`, `CcTargetValue.cpp:128,277` | Landed; multiple Shyalya references must stay distinct |
| `jrad7/mod-dungeon-clear` (`da0bdfbc`) | `ai/playerbot/PullAggroEstimatePolicy.h:3-5`, `runtime/RezHoldPolicy.h:13-14`, `runtime/RunTraceRecords.h:13-17` | Landed; missing from `donor-map.tsv` |
| `NathanHandley/mod-ah-bot-plus` (`f6858329`) | 8 lines/6 files in `runtime/AhBot*` and `runtime/policy/ah/*` | Landed |
| `T-imothy` data/code | `data/sql/world/20261013100000_world.sql:3-5` and `20261013150000_world.sql:3-6` named locations; `ai/playerbot/policy/loot/CreatureAuraKeepoutPolicy.h:13-14` behavior reimplementation | Landed; missing from `donor-map.tsv` |
| `Shyalya` data-only weightscales | `data/sql/world/20260916090001_world.sql:3-5` `shyalya-tortoise-wow@05ba90b2` | Landed seed |
| `mod-playerbots` data-only texts/stats | `data/sql/world/20260913090000_world.sql:2-3` (`b6696bdb`), `20261016193333_world.sql:29-32` donor reference | Landed seeds |
| `comfycraft` | Zero in-file markers in inspected source/SQL/conf; attribution only in Git commit messages and docs; `data/sql/world/20261215230000_world.sql` itself has no donor comment | Landed; provenance recorded externally only |
| `ileboi` | Zero provenance markers in inspected `TortoiseBots-extended` source/SQL/conf | Attributed via documented 27-SHA import in `e4cc50a8e` and movement commits |
| `turtle-agent` plan exports | 225 of 321 world SQL files contain `turtle-agent` / `plan-export` lines (dungeon run-leader plans); 1,079 lines | Generated data; separate from bot-behavior donors |
| `TORTOISEBOTS_VMANGOS_HOST` compatibility guards | 159 lines in 67 files: `ai` 105, `runtime` 32, `commands` 18, `host` 3, `behavior` 1; densest `ai/cmangos-compat-shim.h` (23), `commands/Commander.cpp` (14), `PlayerbotFactory.cpp` (8), `BotManager.cpp` (8) | Landed; host-compat surface |
| `cmangos`/`mangoszero` references | 186 lines/37 code files and 1 SQL line mention `cmangos`; `behavior/Config.h:5,12`, `behavior/Movement.h:13`, `ai/cmangos-compat-shim.h:2,4` | Landed reference lineage |

### Open TODO markers observed

| File:line | Excerpt | Note |
| :--- | :--- | :--- |
| `ai/playerbot/RandomItemMgr.cpp:3875` | `// TODO test` | open TODO |
| `ai/playerbot/strategy/actions/MovementActions.cpp:6292` | `// TODO calculate slow jump (jump + move forward)` | open TODO |
| `ai/playerbot/strategy/values/SpellCastUsefulValue.cpp:51` | `// TODO: workaround` | open TODO |
| `ai/playerbot/strategy/actions/DebugTransportCommands.cpp:58,103` | `std::string sType = "TODO"; // GetMoveTypeStr(type);` | placeholder string, not a work item |
| `ai/playerbot/policy/class/ShamanSituationalTotemPolicy.h:13` | quotes `TODO: tremor totem` from donor/source | informational note |

No `FIXME` or `XXX` markers observed; `HACK` hits are spell/talent identifiers (`HACK_AND_SLASH`).

### Data tables and tracking gaps

- `docs/developers/data/donor-map.tsv`: 43 data rows, 8 columns; dispositions: `adapt` 28, `keep` 4, `adapt (new)` 1, `adapt (reuse)` 1, `reject` 6, `reject (unwired)` 1, `defer` 1, one implemented Tortoise-DB row. Missing rows observed for `jrad7/mod-dungeon-clear`, `T-imothy`, `comfycraft`, `cmangos`, `mangoszero`.
- `docs/developers/data/capabilities.tsv`: 107 data rows, 17 columns; `disposition`: `implement` 95, `adapt` 6, `exclude` 4, plus two combined-value rows; `client_accepted = no` for all 107; `contract_tested` is `no`/qualified-no for 106 (only `AH-PRICE-MIRROR-EMPTY` = `yes`).
- `docs/developers/licensing-audit.md` baseline commit `0774a3e10c5529b315cd7f55306ebeadd94c0f58` is absent from the current clone.
- `docs/manifest.yaml` contains duplicate node id `developers-guild-supply` (2 entries, 64 node entries / 63 unique ids); `verify_okf.py` does not currently reject manifest duplicates.
- Old `CHANGELOG_HISTORY.md` ledger stopped at `c0f7fc690` and omitted 14 later commits; the new history master records all 33 commits (34 including the 2026-12-17 revamp commit).

## Port Candidates

> **Fixed format:** Append-only rows grouped by normalized Port / Source author. Do not rename the section, change the columns, or reorder them. Status vocabulary: `Ported`, `Covered`, `In dump`, `Partial`, `Candidate`, `Deferred`, `Not Ported`, `Superseded`. Port values: `TortoiseWoW`, `herzeleid1337`, `mserajnik`, `Shyalya`, `T-imothy`, `ileboi`, `comfycraft`, `Thorsten42`, `mod-playerbots`, `mod-dungeon-clear`, `mod-ah-bot-plus`, `vmangos`, `TortoiseBots`, `Local`.
> **Aggregation:** This table is the single source for the Twow-Master-Changelog candidate dashboard (unified total progress on Overview; per-author progress and filterable candidate table on the Authors tab). New candidates are appended as rows; statuses are updated in place when something lands or is rejected.

| Port / Source | Component | Donor SHA | Date | Title | Status | Target / Evidence | Criticality |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | --- |
| Shyalya | TortoiseBots | 83a61bc | 2026-09-05 | Chastise crowd-control donor-map row | Covered | donor-map.tsv row | Medium |
| Shyalya | TortoiseBots | 9fa86b4d | 2026-09-05 | Fix playerbot taxi handoff at busy hubs | Ported | adapted in TortoiseBots-extended bf6a975d1 (taxi departure match) | Medium |
| Shyalya | TortoiseBots | 1f9497e | 2026-09-05 | Tortoise 1.18.1 PlayerBots baseline headers | Covered | 30 strategy files paired with mod-playerbots@5397110 | Medium |
| Shyalya | TortoiseBots | 05ba90b2 | 2026-09-09 | Weightscales data seed | Ported | imported data/sql/world/20260916090001_world.sql | Medium |
| T-imothy | TortoiseBots | 7c3405b4 | 2026-09-05 | Complete core audit fixes and stabilize playerbot runtime | Ported | adapted in TortoiseBots-extended 628c0908f (navmesh coordinate guard) | High |
| T-imothy | TortoiseBots | b68dddd3 | 2026-09-05 | Fix bot travel oscillation and taxi liveness | Candidate | TB audit: pending proposal; compare path rebuilds/time to interaction | Medium |
| T-imothy | TortoiseBots | 0fb4d7c | 2026-09-25 | Named-location data seed (FISH_LOCATION / AV points) | Ported | imported data/sql/world 20261013100000 and 20261013150000 | Medium |
| T-imothy | TortoiseBots | 7c3405b4 | 2026-12-17 | Verify AI value-cache ownership (ClearExpiredValues callers) | Candidate | TB audit: source-review follow-up; preserve freshness/cadence/parallelism | High |
| ileboi | TortoiseBots | bca6638ed | 2026-09-26 | Battleground: Ensure bots capture AV towers | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | c37c7481f | 2026-09-05 | Battleground: Fix Balinda/Galvangar bot assault | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 85f03fed4 | 2026-08-26 | Battleground: Fix crash on mounting in BG | Ported | imported in TortoiseBots-extended e4cc50a8e | High |
| ileboi | TortoiseBots | ab9ea2373 | 2026-08-30 | Battleground: Implement bot 'ninja-cap' feature for AV | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | bebe8b282 | 2026-09-23 | Combat: Fix 'auto' and 'behind' stance when bot's target is attacking the bot | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 21a264cc2 | 2026-04-21 | Consumables: Fix Flask usage | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 697c48d30 | 2026-08-31 | Druid: Fix stealth crash | Ported | imported in TortoiseBots-extended e4cc50a8e | High |
| ileboi | TortoiseBots | 36447aafa | 2026-09-10 | Focus Heal: Add 'hard' focus heal mode for bots | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | a154fc5c6 | 2026-09-25 | Init: Fix bot equipment sorting crash | Ported | imported in TortoiseBots-extended e4cc50a8e | High |
| ileboi | TortoiseBots | 6012fa7e7 | 2026-04-21 | Internal: Fix using gameobjects | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 711f7a27b | 2026-09-22 | Internal: Prevent bot resetting strategies if master leaves an instance | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 5435edf66 | 2026-09-11 | Item: Emulate actual item usage with 'item cheat' enabled | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 64a3f2199 | 2026-09-24 | Item: Fix item based bot spell casts | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 1819fbcd8 | 2026-09-18 | Item: Fix sell action nullptr crash | Ported | imported in TortoiseBots-extended e4cc50a8e | High |
| ileboi | TortoiseBots | 37284a538 | 2026-09-09 | Item: Fix server freese from using various bot commands | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | fa0d02b83 | 2026-10-23 | Item: Improve bots using regen items | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 3df725109 | 2026-09-22 | Movement: Fix bot combat movement desync | Ported | adapted in TortoiseBots-extended 8bee85e0b (chase angle) | Medium |
| ileboi | TortoiseBots | 5d6e79803 | 2026-09-24 | Movement: Prevent bot recalculating path if fleeing | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | e4d01b08b | 2026-09-09 | Resurrect: Fix bots accepting resurrection | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | edc0c0223 | 2026-08-30 | Rogue: Fix stealth crash | Ported | imported in TortoiseBots-extended e4cc50a8e | High |
| ileboi | TortoiseBots | abdb3bf8e | 2026-09-26 | RTI: Allow using multiple 'rti' and 'rti cc' marks in an order | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 9eedca13c | 2026-09-10 | Spell: Fix paladin bots buffing group/raid members | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | e52e28a45 | 2026-09-10 | Spell: Improve bot cure logic | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | c0da8fce8 | 2026-09-11 | Stance: Implement "auto" stance | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 3ee50db95 | 2026-04-22 | Stances: Correct orientation if bot is chasing behind their target | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 9ade32e10 | 2026-04-22 | Stances: Fix behind stance | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 98b2651c9 | 2026-04-22 | Stances: Fix combat stances positioning | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 868cc9977 | 2026-09-09 | Strategy: Fix loading bot strategies from DB | Ported | imported in TortoiseBots-extended e4cc50a8e | Medium |
| ileboi | TortoiseBots | 3df725109 | 2026-12-17 | Verify stopping coordinates aboard moving transport | Candidate | TB audit: source review pending / verify stop packet on both hosts | Medium |
| comfycraft | TortoiseBots | dbba0e7e657e11891a33fcd711b1d7519b9c7bae | 2026-12-15 | Add default Warrior/Rogue ranged DPS weightscales | Ported | adapted in TortoiseBots-extended 26026e697 (AGPL-3.0 donor) | Medium |
| comfycraft | TortoiseBots | dbba0e7e657e11891a33fcd711b1d7519b9c7bae | 2026-12-15 | Guard Warrior Charge spline against movement overrides | Ported | adapted in TortoiseBots-extended c4b5b1328 (AGPL-3.0 donor) | Medium |
| comfycraft | TortoiseBots | 4ef215be823f93589d5a2b5ac6490891f30e5e22 | 2026-12-15 | Narrow per-effect immunity check to single-target damage/DoTs | Ported | adapted in TortoiseBots-extended fe5803d9b (AGPL-3.0 donor) | Medium |
| comfycraft | TortoiseBots | f96226e | 2026-12-15 | Reject ARMOR_MISC items with weapon inventory slots | Ported | adapted in TortoiseBots-extended 6dc3f19b3 (AGPL-3.0 donor) | Medium |
| mod-playerbots | TortoiseBots | b6696bdb | 2026-09-13 | ai_playerbot_texts data seed + CombatSpreadPolicy/SpecWeaponPolicy | Ported | data/sql/world/20260913090000_world.sql; policy headers cite b6696bdb (licensing audit inconsistency noted) | Medium |
| mod-playerbots | TortoiseBots | 5397110 | 2026-09-13 | Modern donor baseline headers and strategy ports | Covered | 56 code files Source: mod-playerbots@5397110 (30 paired with Shyalya@1f9497e) | Medium |
| mod-dungeon-clear | TortoiseBots | da0bdfbc | 2026-09-17 | PullAggroEstimatePolicy / RezHoldPolicy / RunTrace provenance | Ported | derived/reimplemented in TortoiseBots-extended policy files (AGPL-3.0-or-later) | Low |
| mod-ah-bot-plus | TortoiseBots | f6858329 | 2026-09-17 | Auction-house bot seller/buyer/pricing/stack logic | Ported | adapted in AhBotService / AhBotItemPool / AhBotPricingPolicy (GPL-2.0-or-later) | Medium |

## Audit timeline (newest first)

### 2026-12-18 — AhBot and Pathfinding safety fixes
- Criticality: High
- Landed `00d99af2b`, `f98fa47da` (#497) and `61e6256ba` (#373); implementation committed, compile/link/tests/runtime and in-game verification pending.

### 2026-12-17 — Baseline provenance and tracking scan (`Baseline provenance & tracking scan`)
- Criticality: Low
- Scanned 2,191 files plus donor checkout metadata; recorded marker counts, TODO lines, SQL/table counts, donor-table counts, and drift. No edits outside documentation.

### 2026-12-16 — PlayerBots donor audit (`PlayerBots donor audit`)
- Criticality: Medium
- Completed source review of `T-imothy`, `Shyalya`, and `ileboi` snapshots; three movement fixes landed; proposals recorded in [PLANS.md](PLANS.md) under PlayerBots donor follow-ups. Audit changed documentation only at the time; source review only, build/DB/in-game evidence tracked separately.

### 2026-12-15 — ComfyCraft audit (`ComfyCraft audit fixes`) and licensing audit (`Licensing audit`)
- Criticality: Medium
- ComfyCraft four fixes and attribution landed. Licensing audit recorded donor matrix and open release gate.

## Audit policy

Criticality backfill: provisional ratings use recorded impact. High covers documented stability or data-integrity risks, Low covers minor or documentation work, and Medium is the working estimate for bounded or less clearly described changes. Reassess provisional ratings when reviewing implementation evidence.

- Append one row to the Audit tracker (plain readable audit name, date, status, progress, port/source category, scope, linked commits, outcome), add the detailed findings section if needed, and prepend a dated `### YYYY-MM-DD ? Title` timeline entry. Do not rename or reorder existing sections or table columns.
- When the maintainer asks for an audit (for example of a donor checkout or a new core/branch), update this file with what commits/behaviours can be imported and update [PLANS.md](PLANS.md) if action is planned. After commits land, update [CHANGELOG_HISTORY.md](CHANGELOG_HISTORY.md) and mark the candidate landed here.
- Keep counts derived from observed commands only; state the scope and date of every scan.
