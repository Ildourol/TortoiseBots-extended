---
id: plans
title: Master Implementation & Remediation Plans
category: developers
summary: Single continuous master file for TortoiseBots-extended implementation plans, remediation stages, donor follow-ups, and plan timeline.
tags: [plans, roadmap, donors, tracking, verification]
relates_to:
  - audits
  - changelog-history
  - vmangos-port
  - developers-donor-hierarchy
---

# TortoiseBots-Extended — Master Implementation & Remediation Plans

> **Single master file:** Every `TortoiseBots-extended` implementation, import, remediation, and verification plan is recorded here. Do not create separate per-plan Markdown files.
> **Companion masters:** Audits and import candidates live in [AUDITS.md](AUDITS.md). Landed commits and change history live in [CHANGELOG_HISTORY.md](CHANGELOG_HISTORY.md).
> **Reality rule:** Record only observed status and evidence. Keep `PLANNED`, `ACTIVE`, `PARTIAL`, `DONE`, `DEFERRED`, and `EXCLUDED` distinct. Never claim build, runtime, database, or in-game verification that was not observed.
> **Read-only reference:** `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\tortoise-wow-original-dev` is strictly read-only for Turtle WoW custom content.

## Current plan

The 2026-12-19 governance, migration integrity and host compatibility policy revision is committed (`e927b5d7f`, `99b87ef9a`): root AGENTS.md policy, supporting docs, six skills/agent definitions, immutable migration manifest/preflight hardening, policy/tracking and host-contract checkers with negative fixtures; independent review findings were fixed and docs/policy checks pass (no source/SQL/config/core changes; builds/SQL/runtime not applicable to this governance task). Separately verify the landed movement fixes in game, then check save reliability and startup pacing on a restored copy at the 1,000-bot load target; review the three PlayerBots donor follow-ups and resolve outstanding licensing/release evidence. The 2026-12-18 AhBot auction map/pointer guards (#497) and Pathfinding MoveMap navmesh/query guards (#373) are committed but await compile/link, test, and runtime verification; config defaults still show four template/code drifts (follow-up plan).

## Overview

| Field | Observed state |
| :--- | :--- |
| Target repository | `Ildourol/TortoiseBots-extended` |
| Working checkout | `TortoiseBots-extended` — branch `vmangos-bots` at `7be147628` (`7be147628f4aa5a6543456b7fd694719e13c2340`), 2026-12-18; governance revision uncommitted in working tree as of 2026-12-19 |
| Upstream base | `origin/main` at `1fa226756` (original TortoiseBots baseline); fork range `origin/main..vmangos-bots` = 43 commits at baseline (exempt administrative tracking commits may advance HEAD without a ledger row) |
| Active / partial plans | 9 (4 in progress, 1 needs verification, 1 open, 3 planned) |
| Open / planned follow-ups | 3 |
| Completed plans | 10 |
| Last planning update | 2026-12-19 — Governance policy revision plan recorded |

### Source categorization rule

Categorize donor work by the **normalized repository author/owner** from the remote URL and branch, not by the checkout folder name alone. Folder suffixes such as `-dev`, `-updated`, `-main`, or snapshot copies are aliases of the same author category.

| Normalized author | Local checkout aliases | Remote / branch |
| :--- | :--- | :--- |
| `tortoisebots` (original) | `TortoiseBots-original-dev`, `TortoiseBots-original-main`; `TortoiseBots-Thorsten42-vmangos` is the Thorsten42 reference fork | `gitlab.com/tortoisebots/TortoiseBots` — `dev` at `1fa226756`, `main` at `36ce7ea46`; Thorsten42 fork `vmangos` at `965c087d2` |
| `Ildourol` (target) | `TortoiseBots-extended` | `github.com/Ildourol/TortoiseBots-extended` — `vmangos-bots` at `7be147628` (baseline; governance revision in working tree) |
| `comfycraft` | `Turtle wow core\comfycraft-source-main` | `github.com/aloofbit/comfycraft-source` — `main` at `a0889b3` |
| `ileboi` / `ileboii` | `Turtle wow core\vmangos-ileboi-playerbots` | `github.com/ileboii/core` — `vmangos-ike3-playerbots` at `27fad4e80` |
| `T-imothy` | `Turtle wow core\tortoise-wow-T-imothy-playerbots` | `github.com/T-imothy/tortoise-wow` — `mantech-turtle` at `0fb4d7c3` |
| `Shyalya` | `Turtle wow core\twow-playerbots-Shyalya` | `github.com/Shyalya/tortoise-wow` — `playerbots-integration-gh` at `deada5f3` |
| `mod-playerbots` | external primary mature-behavior donor (no local checkout in this workspace) | pins referenced in code/docs: `5397110`, `79bd4281`, `b949b50`, `b6696bdb`, `ed54b459` |

## Plan tracker

| Plan | Status | Progress | Port / Source | Scope | Linked commits | Next step | Criticality |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | --- |
| Bot movement fixes & verification | In progress | 70% | T-imothy / Shyalya / ileboi | AI movement and pathfinding: navmesh failure guard, taxi departure selection, same-target chase angle, direct MoveMap navmesh/query read guards (#373) | 628c0908f, bf6a975d1, 8bee85e0b, 61e6256ba | In-game verification of navmesh guard, taxi departure match, and chase angle; compile/link + runtime verification of the MoveMap guard (`61e6256ba`); source review and VMaNGOS Release x64 link + CLI smoke checks recorded; preserve decision cadence, action priorities, and explicit orders. | High |
| PlayerBots donor follow-ups | In progress | 0% | T-imothy / ileboi | PlayerBots donor follow-ups after the 2026-12-16 audit | — | No landed commits yet. Stable approach point for stationary NPCs/objects (b68dddd3), transport stop coordinates check (PlayerbotAI::StopMoving), AI value-cache ownership review (ClearExpiredValues() callers in runtime/PlayerbotRuntimeFacade.cpp:297); compare timing and movement against current build before accepting. | Medium |
| Database save reliability & startup pacing | In progress | 65% | Local | Database reliability, startup pacing, orphan-item cleanup | dbe067feb, f5e1ac12d, dff6e542f | Restored-copy verification at 1,000-bot load; evaluate transactional storage (MyISAM → InnoDB + deadlock retry). RandomBotUpdateInterval=1000, RandomBotsMaxLoginsPerInterval=10, defaults MinRandomBots=1000 / MaxRandomBots=1200; PlayerbotFactory orphan cleanup serialized and mail/auction guarded (f5e1ac12d); Stage 4 removed. | High |
| Licensing audit & release gate | Open | 0% | Multiple | Licensing audit and release gate | — | Resolve headerless/unresolved data-only donor grants (mod-playerbots@b6696bdb, Shyalya@05ba90b2, T-imothy@0fb4d7c), complete per-file donor/notice map, reconcile NOTICE.md / README / release artifacts. | Medium |
| Tracking docs revamp | Done | 100% | Local | Tracking documentation revamp | d6a15c5dd | Replaced old plan/history presentation with continuous PLANS.md, AUDITS.md, and CHANGELOG_HISTORY.md masters; backfilled donor/source categories, 42-commit fork ledger, and 2026-12-17 baseline scan. | Medium |
| Provenance cleanup & open TODO review | Planned | 0% | Local | Provenance cleanup and open TODOs | — | Resolve or triage 6 open TODO lines in 5 files; align donor-map gaps (jrad7, T-imothy, comfycraft, cmangos, mangoszero missing rows); reconcile multiple mod-playerbots pins and the b6696bdb data-only/code-pin ambiguity; fix duplicate developers-guild-supply manifest node id. | Low |
| Verification gaps for recent commits | Planned | 0% | Local | Verification ledger for late commits lacking dedicated validation records | dff6e542f, 1670108e1, 0610ec79c, fe7ffdd6e, 00d99af2b, f98fa47da, 61e6256ba | Record checks when authorized; no compile/link/test/runtime records exist for the 2026-12-18 AhBot map/UAF guards (#497) and Pathfinding navmesh/query guards (#373); earlier dff6e542f, 1670108e1, 0610ec79c, fe7ffdd6e also lack dedicated entries. | High |
| AhBot auction map & pointer safety | Needs verification | 100% | Local | AhBot direct AuctionHouse map locking, post-buyout/mail UAF and null item-proto guards (#497) | 00d99af2b, f98fa47da | Compile/link, targeted tests, and runtime verification of AH buy/cancel/cleanup under bot load; review lock ordering and UAF paths; preserve pricing/orders. | High |
| Governance, migration integrity and host compatibility policy revision | Done | 100% | Multiple | Root AGENTS.md policy revision, supporting docs/skills/agent definitions, immutable migration manifest/preflight hardening, policy/tracking and host-contract checkers with negative fixtures | e927b5d7f, 99b87ef9a | Independent review findings fixed; committed in `e927b5d7f` (governance/docs/skills/agents) and `99b87ef9a` (tools/manifest/checks). Docs/policy checks pass: OKF, policy docs, migration policy, 21+14+16 unit tests, host contracts active/original, preflight, immutable SQL checksums unchanged. Not run: builds/SQL/runtime (not authorized/needed for governance task); config defaults drifts recorded as follow-up. | High |
| Config defaults baseline remediation | Planned | 0% | Local | Resolve 4 baseline template/code default drifts (`MinRandomBots`/`MaxRandomBots`/`RandomBotUpdateInterval`/`RandomBotsMaxLoginsPerInterval`), `AsyncTravelPartitions` conf note vs active default and missing `TortoiseBots.Observability` template key | — | Capture intended owner values and fix code/template/docs together in a separate authorized config/runtime task; preserve solo-GM defaults and bot-alive policy. | High |

## Completed plans

| Plan | Status | Progress | Port / Source | Scope | Linked commits | Outcome / evidence | Criticality |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | --- |
| Crash, battleground & gameplay fixes | Done | 100% | Multiple | Original TortoiseBots lineage + donor fixes | e4cc50a8e | Recorded as applied, built, and deployed (c17d7661f): WG flag null guards, stealth target guards, AV tactics, chase/stance geometry, flask classification, portal/cure validation. | High |
| Performance & zero-alloc optimizations | Done | 100% | Local | Local optimization work | e4cc50a8e | Recorded as applied, built, deployed (c17d7661f): zero-alloc engine push/cache, std::to_chars, unordered_map/lookup cache, AI_VALUE_REF migrations, lock-free packet fast reject. | Medium |
| Build isolation & CMake hygiene | Done | 100% | Local | Local build work | 67b2b1a53, c0f7fc690 | 67b2b1a53 isolated mod_tortoisebots static target; c0f7fc690 removed duplicate BotCommandContext.cpp and stale include paths. | Medium |
| ComfyCraft audit fixes | Done | 100% | comfycraft | comfycraft-source-main: dbba0e7, 4ef215b, f96226e | c4b5b1328, fe5803d9b, 6dc3f19b3, 26026e697, 2fbd4e51f | Landed in c4b5b1328, fe5803d9b, 6dc3f19b3, 26026e697; attribution recorded in 2fbd4e51f. See [AUDITS.md](AUDITS.md#comfycraft-audit-fixes). | Medium |
| Startup bot login pacing | Done | 100% | Local | Local config (ai/playerbot/aiplayerbot.conf.dist.in) | dbe067feb | RandomBotUpdateInterval 500 → 1000, RandomBotsMaxLoginsPerInterval 30 → 10; later defaults MinRandomBots=1000 / MaxRandomBots=1200 (dff6e542f). | Medium |
| Serialized orphan-item cleanup | Done | 100% | Local | Local PlayerbotFactory + core Stage 1 | f5e1ac12d | Transaction serialized by owner_guid, with mail_items / auction exclusion guards (f5e1ac12d). | Medium |
| Guild-order unknown-type fallback | Done | 100% | Local | Local runtime/GuildOrderSearchPolicy.h | b88d306c8 | b88d306c8 returns false for unrecognized order type; earlier MSVC C4715 warning reported absent in the VMaNGOS Release x64 link. | Medium |
| Basic module logging default | Done | 100% | Local | Local config/runtime | 0c08acdcd | 0c08acdcd sets template, fallback, and docs to log level 1 (Basic). | Low |
| RtiTargetValue stack-overflow fix | Done | 100% | Local | Local AI fix | aa9882a78 | aa9882a78 qualifies RtiTargetValue::Calculate() in CalculateFocus. | High |
| Initial Turtle VMaNGOS port | Done | 100% | TortoiseBots | Base TortoiseBots 1fa226756 → VMaNGOS host | c2dcae73a, 399834bc1, 6c8dcba19 | c2dcae73a, 399834bc1, 6c8dcba19; compatibility boundary, SQL column mappings, migration preflight and tests. | Medium |

## Plan timeline (newest first)

### 2026-12-19 — Governance, migration integrity and host compatibility policy revision
- **Scope:** root `AGENTS.md` revision, aligned supporting docs, six skills/agent definitions under `.agents/`, immutable migration manifest/preflight hardening, policy/tracking and host-contract checkers with negative fixtures; read-only discovery with 15 DeepSeek workers + lead and one independent review.
- **Landed:** `e927b5d7f` (governance policy, supporting docs, skills/agents) and `99b87ef9a` (manifest, preflight/checker hardening and negative-fixture tests). Independent review findings fixed; docs/policy checks pass; no source, SQL, config, core or reference checkout changed; 359 module SQL files SHA-256 unchanged. Details/conflict register in [AUDITS.md](AUDITS.md#governance-migration-integrity-and-host-compatibility-policy-audit-2026-12-19). Follow-up administrative tracking commit exempt from self-recording.

### 2026-12-18 — AhBot and Pathfinding safety fixes

- **Landed:** `00d99af2b` (AhBot post-buyout/mail UAF + null item-proto guard, #497), `f98fa47da` (direct AuctionHouse map-scan locking guards, #497), `61e6256ba` (direct MoveMap navmesh/query read guards, #373). Implementation committed; no compile/link/test/runtime verification recorded.

### 2026-12-17 — Tracking revamp baseline and source scan
- **Source:** local documentation work + read-only DeepSeek audits of TortoiseBots-extended, donor checkouts, and core/Twow-Master-Changelog.
- **Changed:** initialized continuous `PLANS.md`, `AUDITS.md`, and `CHANGELOG_HISTORY.md`; recorded 33-commit fork ledger, donor provenance scan, module/table counts, and open follow-ups. No component code, SQL, configuration, or build output was changed.

### 2026-12-16 — Stage F Stage 2, startup pacing, movement fixes, donor audit
- **Landed:** startup login pacing and serialized orphan cleanup (`dbe067feb`, `f5e1ac12d`); responsive movement fixes (`628c0908f` T-imothy, `bf6a975d1` Shyalya, `8bee85e0b` ileboi); guild-order fallback (`b88d306c8`); config defaults `MinRandomBots=1000` / `MaxRandomBots=1200` (`dff6e542f`); logging default (`0c08acdcd`).
- **Audit:** PlayerBots donor audit of T-imothy `0fb4d7c3`, Shyalya `deada5f3`, ileboi `27fad4e80` completed as source review; proposals recorded under PlayerBots donor follow-ups. No live database or in-game verification exercised for movement fixes.

### 2026-12-15 — ComfyCraft fixes, build isolation, lifecycle hooks, stack-overflow fix
- **Landed:** ComfyCraft four fixes + attribution (`c4b5b1328`, `fe5803d9b`, `6dc3f19b3`, `26026e697`, `2fbd4e51f`); static target isolation (`67b2b1a53`); staged character migration ledger registration (`c17d7661f`); `ScriptMgr` `OnBotLogin`/`OnBotLogout` hooks (`57020af60`); `RtiTargetValue` fix (`aa9882a78`).

### 2026-12-14 — Initial VMaNGOS port and runtime overhaul
- **Landed:** initial port from TortoiseBots `1fa226756` (`c2dcae73a`), VMaNGOS defaults/adaptations (`399834bc1`), SQL column alignment (`6c8dcba19`, `43792cce6`), worker pool/travel locks (`9f72b2d28`), multi-donor `ileboi` import batch and local performance/multithreading work (`e4cc50a8e`).

## Plan policy

Criticality backfill: provisional ratings use recorded impact. High covers documented stability or data-integrity risks, Low covers minor or documentation work, and Medium is the working estimate for bounded or less clearly described changes. Reassess provisional ratings when reviewing implementation evidence.

- When asked to audit a donor checkout (for example `T-imothy`, `Shyalya`, `ileboi`, or `comfycraft-source-main`), record findings and import candidates in [AUDITS.md](AUDITS.md) and update the Plan tracker with any actionable plan/status change. When commits are made, append them to [CHANGELOG_HISTORY.md](CHANGELOG_HISTORY.md).
- Keep donor attribution by **normalized author/category** and include the local checkout alias, remote/branch, commit SHA, and evidence.
- Preserve the project realm policy: private solo GM realm, bot responsiveness, explicit orders, and gameplay fidelity take priority; skip commercial/multi-player-only and player-fairness work.
- Validation for docs/config-only changes: run the repository's OKF/document checks and `git diff --check`; never claim a build or runtime result without observed output.
