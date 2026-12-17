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

## Overview

| Field | Observed state |
| :--- | :--- |
| Target repository | `Ildourol/TortoiseBots-extended` |
| Working checkout | `TortoiseBots-extended` — branch `vmangos-bots` at `fe7ffdd6e` (`fe7ffdd6ee39f4bf80ec9a9af6fc86b1f4adbba4`), clean on 2026-12-17 |
| Upstream base | `origin/main` at `1fa226756` (original TortoiseBots baseline); fork range `origin/main..vmangos-bots` = 33 commits |
| Active / partial plans | 5 (`TB-P01`–`TB-P05`) |
| Open / planned follow-ups | 2 (`TB-P06`, `TB-P07`) |
| Completed stages | Stage B, Stage C, Stage D, Stage E, Stage F items 27 and 29, guild-order fallback, basic logging default, `RtiTargetValue` stack-overflow fix |
| Last planning update | 2026-12-17 — tracking revamp baseline |

### Source categorization rule

Categorize donor work by the **normalized repository author/owner** from the remote URL and branch, not by the checkout folder name alone. Folder suffixes such as `-dev`, `-updated`, `-main`, or snapshot copies are aliases of the same author category.

| Normalized author | Local checkout aliases | Remote / branch |
| :--- | :--- | :--- |
| `tortoisebots` (original) | `TortoiseBots-original-dev`, `TortoiseBots-original-main`; `TortoiseBots-Thorsten42-vmangos` is the Thorsten42 reference fork | `gitlab.com/tortoisebots/TortoiseBots` — `dev` at `1fa226756`, `main` at `36ce7ea46`; Thorsten42 fork `vmangos` at `965c087d2` |
| `Ildourol` (target) | `TortoiseBots-extended` | `github.com/Ildourol/TortoiseBots-extended` — `vmangos-bots` at `fe7ffdd6e` |
| `comfycraft` | `Turtle wow core\comfycraft-source-main` | `github.com/aloofbit/comfycraft-source` — `main` at `a0889b3` |
| `ileboi` / `ileboii` | `Turtle wow core\vmangos-ileboi-playerbots` | `github.com/ileboii/core` — `vmangos-ike3-playerbots` at `27fad4e80` |
| `T-imothy` | `Turtle wow core\tortoise-wow-T-imothy-playerbots` | `github.com/T-imothy/tortoise-wow` — `mantech-turtle` at `0fb4d7c3` |
| `Shyalya` | `Turtle wow core\twow-playerbots-Shyalya` | `github.com/Shyalya/tortoise-wow` — `playerbots-integration-gh` at `deada5f3` |
| `mod-playerbots` | external primary mature-behavior donor (no local checkout in this workspace) | pins referenced in code/docs: `5397110`, `79bd4281`, `b949b50`, `b6696bdb`, `ed54b459` |

## Plan register

| Plan ID | Status | Scope | Source / donor | Summary and next check |
| :--- | :--- | :--- | :--- | :--- |
| **TB-P01** | **PARTIAL** — implementation landed, verification pending | AI movement: navmesh failure guard, taxi departure selection, same-target chase angle | `T-imothy 7c3405b4`, `Shyalya 9fa86b4d`, `ileboi 3df725109` | Landed in `628c0908f`, `bf6a975d1`, `8bee85e0b`. Source review and VMaNGOS Release x64 link + CLI smoke checks recorded; in-game verification of the three behaviours independently remains pending. Preserve decision cadence, action priorities, and explicit orders. |
| **TB-P02** | **ACTIVE** — proposals pending maintainer decision | PlayerBots donor follow-ups after the 2026-12-16 audit | `T-imothy 7c3405b4` / `b68dddd3`, `ileboi 3df725109` | Pending: stable approach point for stationary NPCs/objects (`b68dddd3`); confirm stop-packet coordinates aboard moving transports (`PlayerbotAI::StopMoving`); verify AI value-cache ownership (`ClearExpiredValues()` callers in `runtime/PlayerbotRuntimeFacade.cpp:297`). Compare timing and movement against current build before accepting. |
| **TB-P03** | **PARTIAL** — Stage 1–2 DONE, Stage 3 PLANNED | Database reliability, startup pacing, orphan-item cleanup | `core` + `TortoiseBots-extended` | `RandomBotUpdateInterval=1000`, `RandomBotsMaxLoginsPerInterval=10`, defaults `MinRandomBots=1000` / `MaxRandomBots=1200`; `PlayerbotFactory` orphan cleanup serialized and mail/auction guarded (`f5e1ac12d`); Stage 4 removed. Next: restored-copy verification at 1,000-bot load and evaluate transactional storage (`MyISAM` → `InnoDB` + deadlock retry). |
| **TB-P04** | **OPEN** | Licensing audit and release gate | Donor matrix in [licensing audit](developers/licensing-audit.md) | Resolve headerless/unresolved data-only donor grants (`mod-playerbots@b6696bdb`, `Shyalya@05ba90b2`, `T-imothy@0fb4d7c`), complete per-file donor/notice map, and reconcile `NOTICE.md` / README / release artifacts. |
| **TB-P05** | **DONE 2026-12-17** | Tracking documentation revamp | Local documentation work | Replaced old plan/history presentation with continuous `PLANS.md`, `AUDITS.md`, and `CHANGELOG_HISTORY.md` masters; backfilled donor/source categories, 33-commit fork ledger, and 2026-12-17 baseline scan. |
| **TB-P06** | **PLANNED** | Provenance cleanup and open TODOs | Local source scan | Resolve or triage 6 open `TODO` lines in 5 files; align donor-map gaps (`jrad7`, `T-imothy`, `comfycraft`, `cmangos`, `mangoszero` missing rows); reconcile multiple `mod-playerbots` pins and the `b6696bdb` data-only/code-pin ambiguity; fix duplicate `developers-guild-supply` manifest node id. |
| **TB-P07** | **PLANNED** | Verification ledger for late commits lacking dedicated validation records | `Ildourol` local commits | Earlier docs did not record dedicated verification entries for `dff6e542f`, `1670108e1`, `0610ec79c`, `fe7ffdd6e`. Build/tests/runtime were not re-run for the documentation revamp; record checks when next authorized. |

## Completed plan stages

| Stage | Status | Source scope | Observed evidence / notes |
| :--- | :--- | :--- | :--- |
| **Stage B** — TortoiseBots Crash, BG & Gameplay Fixes (items 7–13) | **DONE** | Original TortoiseBots lineage + donor fixes | Recorded as applied, built, and deployed (`c17d7661f`): WG flag null guards, stealth target guards, AV tactics, chase/stance geometry, flask classification, portal/cure validation. |
| **Stage C** — Performance & Zero-Alloc Optimizations (items 14–20) | **DONE** | Local optimization work | Recorded as applied, built, deployed (`c17d7661f`): zero-alloc engine push/cache, `std::to_chars`, `unordered_map`/lookup cache, `AI_VALUE_REF` migrations, lock-free packet fast reject. |
| **Stage D** — Build Isolation & CMake Hygiene (`C1`, `M8`) | **DONE** | Local build work | `67b2b1a53` isolated `mod_tortoisebots` static target; `c0f7fc690` removed duplicate `BotCommandContext.cpp` and stale include paths. |
| **Stage E** — ComfyCraft Audit Fixes (items 23–26) | **DONE 2026-12-15** | `comfycraft-source-main`: `dbba0e7`, `4ef215b`, `f96226e` | Landed in `c4b5b1328`, `fe5803d9b`, `6dc3f19b3`, `26026e697`; attribution recorded in `2fbd4e51f`. See [AUDITS.md](AUDITS.md#tb-aud-002--comfycraft-audit-fixes). |
| **Stage F item 27** — Startup bot login pacing | **DONE 2026-12-16** | Local config (`ai/playerbot/aiplayerbot.conf.dist.in`) | `RandomBotUpdateInterval` `500` → `1000`, `RandomBotsMaxLoginsPerInterval` `30` → `10`; later defaults `MinRandomBots=1000` / `MaxRandomBots=1200` (`dff6e542f`). |
| **Stage F item 29** — Serialized orphan-item cleanup | **DONE 2026-12-16** | Local `PlayerbotFactory` + `core` Stage 1 | Transaction serialized by `owner_guid`, with `mail_items` / `auction` exclusion guards (`f5e1ac12d`). |
| Guild-order unknown-type fallback | **DONE 2026-12-16** | Local `runtime/GuildOrderSearchPolicy.h` | `b88d306c8` returns `false` for unrecognized order type; earlier MSVC C4715 warning reported absent in the VMaNGOS Release x64 link. |
| Basic module logging default | **DONE 2026-12-16** | Local config/runtime | `0c08acdcd` sets template, fallback, and docs to log level 1 (Basic). |
| `RtiTargetValue` stack-overflow fix | **DONE 2026-12-15** | Local AI fix | `aa9882a78` qualifies `RtiTargetValue::Calculate()` in `CalculateFocus`. |
| **Initial Turtle VMaNGOS port** | **DONE 2026-12-14** | Base `TortoiseBots` `1fa226756` → VMaNGOS host | `c2dcae73a`, `399834bc1`, `6c8dcba19`; compatibility boundary, SQL column mappings, migration preflight and tests. |

## Plan timeline (newest first)

### 2026-12-17 — Tracking revamp baseline and source scan
- **Source:** local documentation work + read-only DeepSeek audits of TortoiseBots-extended, donor checkouts, and core/Twow-Master-Changelog.
- **Changed:** initialized continuous `PLANS.md`, `AUDITS.md`, and `CHANGELOG_HISTORY.md`; recorded 33-commit fork ledger, donor provenance scan, module/table counts, and open follow-ups. No component code, SQL, configuration, or build output was changed.

### 2026-12-16 — Stage F Stage 2, startup pacing, movement fixes, donor audit
- **Landed:** startup login pacing and serialized orphan cleanup (`dbe067feb`, `f5e1ac12d`); responsive movement fixes (`628c0908f` T-imothy, `bf6a975d1` Shyalya, `8bee85e0b` ileboi); guild-order fallback (`b88d306c8`); config defaults `MinRandomBots=1000` / `MaxRandomBots=1200` (`dff6e542f`); logging default (`0c08acdcd`).
- **Audit:** PlayerBots donor audit of T-imothy `0fb4d7c3`, Shyalya `deada5f3`, ileboi `27fad4e80` completed as source review; proposals recorded under `TB-P02`. No live database or in-game verification exercised for movement fixes.

### 2026-12-15 — ComfyCraft fixes, build isolation, lifecycle hooks, stack-overflow fix
- **Landed:** ComfyCraft four fixes + attribution (`c4b5b1328`, `fe5803d9b`, `6dc3f19b3`, `26026e697`, `2fbd4e51f`); static target isolation (`67b2b1a53`); staged character migration ledger registration (`c17d7661f`); `ScriptMgr` `OnBotLogin`/`OnBotLogout` hooks (`57020af60`); `RtiTargetValue` fix (`aa9882a78`).

### 2026-12-14 — Initial VMaNGOS port and runtime overhaul
- **Landed:** initial port from TortoiseBots `1fa226756` (`c2dcae73a`), VMaNGOS defaults/adaptations (`399834bc1`), SQL column alignment (`6c8dcba19`, `43792cce6`), worker pool/travel locks (`9f72b2d28`), multi-donor `ileboi` import batch and local performance/multithreading work (`e4cc50a8e`).

## Plan policy

- When asked to audit a donor checkout (for example `T-imothy`, `Shyalya`, `ileboi`, or `comfycraft-source-main`), record findings and import candidates in [AUDITS.md](AUDITS.md) and update this plan register with any actionable plan/status change. When commits are made, append them to [CHANGELOG_HISTORY.md](CHANGELOG_HISTORY.md).
- Keep donor attribution by **normalized author/category** and include the local checkout alias, remote/branch, commit SHA, and evidence.
- Preserve the project realm policy: private solo GM realm, bot responsiveness, explicit orders, and gameplay fidelity take priority; skip commercial/multi-player-only and player-fairness work.
- Validation for docs/config-only changes: run the repository's OKF/document checks and `git diff --check`; never claim a build or runtime result without observed output.
