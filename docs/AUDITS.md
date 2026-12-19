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

The 2026-12-19 governance audit recorded the conflict register for agent policy, host compatibility, migration integrity, snapshot/persistence, provenance, thread/performance, config/TBM, build isolation and tracking; the policy revision, skills/agents and minimal checkers are committed in `e927b5d7f` and `99b87ef9a`, independent review findings were fixed, and source/doc checks pass (no source, SQL, config or core changes; builds/SQL/runtime not applicable to this governance task). The donor review identified three movement fixes that landed and still need in-game verification; ComfyCraft fixes and the baseline provenance scan are recorded. Open findings cover stable approach points, transport stop coordinates, AI value-cache ownership, and donor licensing and release gates. The 2026-12-18 AhBot auction map/pointer guards (#497) and Pathfinding navmesh/query guards (#373) remain committed without compile/test/runtime verification; config defaults showed four baseline template/code drifts and tracking had stale HEAD/count claims and a split ledger, recorded in the conflict register for follow-up.

## Overview

| Field | Observed state |
| :--- | :--- |
| Last audit update | 2026-12-19 |
| Baseline | `TortoiseBots-extended` `vmangos-bots` at `7be147628`; fork base `1fa226756`; 43 commits |
| Registered audits | 6 |
| Landed audit-driven fixes | ComfyCraft four fixes (`c4b5b1328`, `fe5803d9b`, `6dc3f19b3`, `26026e697`); movement fixes from `T-imothy`/`Shyalya`/`ileboi` (`628c0908f`, `bf6a975d1`, `8bee85e0b`) |
| Open import/verification candidates | Stable approach point (`T-imothy b68dddd3`); stop coordinates aboard moving transport (`ileboi 3df725109`); AI value-cache ownership review; in-game movement verification; licensing release gate; compile/test/runtime verification of AhBot map/UAF guards (#497) and Pathfinding navmesh/query guards (#373) |
| Fast source-scan baseline | 2,191 files scanned across `ai/`, `runtime/`, `host/`, `commands/`, `behavior/`, `conf/`, `data/sql/` — see the TortoiseBots baseline provenance scan |

### Source categorization

Audits group findings by the normalized repository author/owner (from remote and branch), with checkout folder aliases recorded alongside. Examples: `T-imothy` (`tortoise-wow-T-imothy-playerbots`), `Shyalya` (`twow-playerbots-Shyalya`), `ileboi`/`ileboii` (`vmangos-ileboi-playerbots`), `comfycraft` (`comfycraft-source-main`), `tortoisebots` original (`TortoiseBots-original-dev`/`-main`), `Thorsten42` (`TortoiseBots-Thorsten42-vmangos`), `mod-playerbots` (external donor pins), `jrad7` (`mod-dungeon-clear`), `NathanHandley` (`mod-ah-bot-plus`).

## Source repository index (observed 2026-12-17)

| Category | Local checkout / source | Remote / branch | Observed HEAD / date | Role |
| :--- | :--- | :--- | :--- | :--- |
| `Ildourol` (target) | `TortoiseBots-extended` | `github.com/Ildourol/TortoiseBots-extended` — `vmangos-bots` | `7be147628` — 2026-12-18 | Active target |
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
| Governance, migration integrity and host compatibility policy audit | 2026-12-19 | Complete | 100% | Multiple | Agent policy, migration/snapshot, host compatibility, AI/donor provenance, thread/performance, config/TBM, build isolation and tracking audit; 15 DeepSeek workers + lead + independent review | e927b5d7f, 99b87ef9a | Conflict register recorded below; governance revision/skills/agents/checkers committed and independent review findings fixed; source/doc checks pass (no build/SQL/runtime), no core/SQL/config/source changed; config-default drift and other findings queued as follow-ups. | High |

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

## Governance, migration integrity and host compatibility policy audit (2026-12-19)

### Scope and evidence

Read-only discovery used 15 DeepSeek workers plus the lead in T3 Code against Extended baseline `vmangos-bots` `7be147628` (clean at start; 43 commits over `origin/main` `1fa226756`), read-only sibling checkouts (active core `Ildourol/core` `main` `2ae216115` dirty and ahead of `data/vmangos/baseline.json` `target_core_baseline` `f75436b16`; original Turtle host `tortoise-wow-original-dev` branch `1181dev` `a4972d9a` observed dirty with untracked `issues/`; original module `TortoiseBots-original-dev` `1fa226756` clean; `Twow-Master-Changelog` pull-only and pre-dirty) and `docs/`/`tools/`. The worktree started clean; no core, source, SQL, config, reference or external repository was modified. 359 module migration files (321 world + 38 character) were SHA-256 captured before edits (`C:\Users\Admin\AppData\Local\Temp\opencode\tb-policy-baseline\migration-sha256.txt`) and compared afterward.

### Conflict register

| Path | Section | Current rule | Evidence | Risk | Replacement | Owner | Test |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `AGENTS.md` | Scope / host identity | Called "core" the original `tortoise-wow`; linked missing `../../AGENTS.md`; did not define active VMaNGOS vs original host/module | `AGENTS.md:5,7,20-28`; parent file absent; `core/AGENTS.md` and `Twow-Master-Changelog/AGENTS.md` show active `Ildourol/core` | High: edits/evidence against wrong host, broken realm policy | Inline solo-GM scope; explicit role table (active VMaNGOS, original Turtle, original module, donors, pull-only hub, live repack); remove dead parent link | Lead / `AGENTS.md` | `verify_policy_docs.py` broken-link/stale-token + required-declaration checks |
| `AGENTS.md`, `CONTRIBUTING.md`, `AGENTIC_GUIDELINES.md`, `README.md` | Contribution/branch workflow | Universal issue→branch→PR→`dev`/`main`, fresh-session every step, target `tortoise-wow main`; `origin/dev` absent; fork default `vmangos-bots` | `CONTRIBUTING.md:9-55`; `AGENTIC_GUIDELINES.md:25-39`; `README.md:23-31`; refs show no `origin/dev`, ahead 1 | High: agents block on nonexistent remote workflow or open unwanted PRs | Split local fork workflow (maintainer task/plan/audit spec, no remote issue/PR/push, one T3 orchestration + independent review) from upstream-only flow; label GitLab CI/templates upstream | Lead / CONTRIBUTING + AGENTIC + AGENTS | `verify_policy_docs.py` stale-token/declaration + doc review |
| `AGENTS.md`, `CONTRIBUTING.md`, `.gitattributes`, `tools/verify_all.sh` | Migration immutability / updater semantics | Unqualified "never edit applied" plus original-host "content changed re-runs" and no-DELIMITER wording; gate checked only `origin/main`, `origin/dev` committed MDR | `AGENTS.md:77`; `CONTRIBUTING.md:64-69`; `tools/verify_all.sh:19-31`; active `Master.cpp:1107-1218` ID-only ledger, module scanner no DELIMITER/`/*!*/`, skips TortoiseBots, autocommit; original `AutoUpdater.cpp` SHA-1 content-hash re-run | Critical: agents could edit applied SQL expecting re-run or stage SQL the host ignores; false gate assurance | Draft vs immutable/unknown forward-only rule; host-specific updater contract; immutable per-file manifest; verify_all checks origin/main + origin/vmangos-bots + working tree + manifest; never claim transactions | Lead / AGENTS + vmangos-port + tooling | `verify_migration_policy.py` changed/removed/renamed/forbidden/draft/collision fixtures; `test_vmangos_port.py`; `verify_all.sh` bash syntax |
| `tools/prepare_vmangos_migrations.py`, `docs/developers/vmangos-port.md` | VMaNGOS staging/ledger | Staging renamed `*_char.sql`→`*_characters.sql` and emitted unconditional `DELETE FROM migrations`; aggregate hashes only; no revision drift report; ledger rows recorded module source filename | Script `108-132`; active `Master.cpp:1107-1213`; `baseline.json`; 35 staged / 3 skipped | High: could delete genuine core migration rows; changed applied file hidden by refreshed aggregate | Manifest check of immutable entries; added drafts require explicit `--include-drafts`; registration insert-only by default with opt-in `--cleanup-legacy-migrations`; new output directory required; report core HEAD/dirty drift; docs require apply→verify→register, source `<id>_char.sql` under `TortoiseBots`, never `characters.migrations` | Lead / script + vmangos-port | `test_vmangos_port.py` (14 tests: changed/removed/draft/old layout/registration/cleanup opt-in/line endings/committed manifest) |
| `AGENTS.md`, `docs/developers/vmangos-port.md` | Snapshot & persistence | "Snapshot already contains module world data" omitted post-snapshot world SQL; ownership/GUID transfer only prose | `baseline.json`; snapshot hash matched `a86ee3…`; `20261215230000_world.sql` `rgddps` rows absent from snapshot; original `20260928100000_world.sql` deletes recruiters then fails on columns; `tortoise_bots_hire`/pool/claimed/AH registries GUID-keyed | High/Critical: replaying original world SQL or raw-copying hire registry could delete wrong characters or silently miss data | Preserve snapshot, never replay original world SQL; report post-snapshot world staging gap; require approved backups, exact GUID/account validation before transfer; no DB/reset/ledger repair in governance tasks; future disposable MariaDB fresh/upgrade/retry tests | Lead / docs | Source review + `verify_migration_policy.py` snapshot SHA/core-drift report (no SQL executed) |
| `AGENTS.md`, `docs/developers/host-api.md`, `docs/developers/architecture.md`, `tools/verify_penqle_host_contract.sh` | Host contract/build matrix | Universal "core must build without module" with `BUILD_LEGACY_PLAYERBOTS` typo; `build-core-only` enabled legacy bots as bot-free; host check required original `src/game/` paths and failed active `Server/` layout; claimed 5-second reaper/character lock; claimed both-host zero coupling | Active `World.h`, `Server/*`, `modules/CMakeLists.txt` fatal guard, `cmake/options.cmake` `BUILD_PLAYERBOTS` OFF default, `TortoiseBots.cmake:145-185,448-454`; original `HeadlessSessionMgr` lock; no 5 s timer found | High: no passing active-host gate; legacy-enabled mistaken for bot-free; inaccurate lifecycle docs | Explicit host-aware script `--host auto`/`vmangos`/`original` (active `Server/` tokens + CMake phases/mutual-exclusion/legacy gating; original layout + raw legacy scan); fail closed without `--core`; docs define true bot-free `-DMODULES=disabled -DBUILD_PLAYERBOTS=OFF`, separate legacy test, dashboard download OFF, C++14 core/C++17 target; remove false lock/reaper claims; record host pair | Lead / script + host-api/architecture | Script exits: active 0, original 0, wrong-layout 1, no-core 2; `test_vmangos_port.py` old-layout negative |
| `AGENTS.md` | Typed packets/SQL contracts | Referenced nonexistent `vmangos-compat/VmangosSessionHandlers.h` and `gen_session_handlers.py`; asserted SQL unknown columns as compile-time | No such files/history in Extended; donor-only copies in Thorsten42; actual `host/BotOpcode.h::HandleBotOpcode`; active `DatabaseMysql.cpp` maps `ER_BAD_FIELD_ERROR`/`ER_NO_SUCH_TABLE` to runtime assert | High: agents might hand-edit/reintroduce wrong generator or misjudge SQL risk | Document actual wrapper and `TB_COL_*`; forbid raw `WorldPacket` to typed handlers/hand-edited generated files; donor-only compatibility files require approval + tracked file + core SHA + `--check`; runtime SQL assertion semantics | Lead / AGENTS + host-compatibility skill | Source review; `verify_penqle_host_contract.sh` active tokens |
| `AGENTS.md`, `docs/developers/donor-hierarchy.md`, `docs/developers/licensing-audit.md` | AI/donor authority | `mod-playerbots` "gold standard" without limits; donor hierarchy listed original `tortoise-wow` as current core; no donor history/licence gates in AGENTS | `AGENTS.md:15,67`; `donor-hierarchy.md:18-38`; `NOTICE.md:27-60`; `licensing-audit.md:33-65`; `AUDITS.md:112-116` | High: porting unavailable/WotLK behavior or violating licence/notice gates | Evidence hierarchy with governing requirements, observed runtime, original Turtle custom content, active VMaNGOS host, stock VMaNGOS, local/original module, mod-playerbots preferred donor not authority, historical forks secondary; donor history/revert check, pinned grant/notices/AGPL-only/unresolved-data approval, donor-map entry; reimplementation vs cherry-pick provenance | Lead / donor-hierarchy + AGENTS | Doc review; `verify_policy_docs.py` links/declarations |
| `AGENTS.md`, `docs/developers/architecture.md`, `docs/developers/host-api.md` | Thread safety & performance | Prescriptive donor recipe (`std::queue::swap()` on `UpdateAI`, uniform `std::shared_mutex`); absolute O(rows) and "measure rather than guess" without protocol; conflicting world-thread-only statement | Actual `WorldThreadQueue.h`/`BotCommandQueue.h` vector swap, mutex released before callbacks; `BotHostAdapter.cpp` drain; `BotManager.cpp` worker prewarm; `host-api.md:350-381`; `BOTPERF`/`SLOWBOT` docs | High: recipe can cause lock inversion/cross-thread AI mutation; unmeasured claims | Explicit ownership (world thread, GUID-copy off-world, documented map-thread/worker-prewarm exceptions), synchronization properties not primitives, lock order/no locks across callbacks, bounded ordered queues, shutdown ordering, deferred reentrant removal; report lock mismatches as bug candidates; measured 30 s BOTPERF/SLOWBOT fields + in-game smoke; no activity throttling | Lead / AGENTS + thread-performance skill | Doc review; `verify_policy_docs.py` required skill/agent frontmatter |
| `AGENTS.md`, `docs/developers/vmangos-port.md` | Build/runtime isolation | Docker dev loop treated as mandatory while `../tortoise-docker` absent; fixed shared build dirs no per-task ownership; `build-all-modules`/`staging-repack-sql` inside live repack; `start-server.bat` auto-applies DB migrations | `AGENTS.md:72,89,93`; `scripts/sync-to-docker.sh`; live `Turtle wow server vmangos` and `build-server.bat`; `verify_all.sh` silently skipped missing siblings | High: agents could build/restart wrong target or collide caches/DB | Per-task directories under `vmangos-test-builds\agent-builds\<task>`/`staging-<task>`; shared dirs single-owner; Docker script optional-only; live repack single-owner and no restart/deploy/DB mutation without approval; record cache flags/loader count; `verify_all.sh` resolves working Python, auto-detects verified repack DBC/core path, reports skips | Lead / AGENTS + vmangos-port + verify_all | Bash syntax; `verify_all.sh` run recorded in history |
| `AGENTS.md`, `tools/verify_okf.py`, `tools/verify_all.sh`, `docs/server/configuration.md` | Config/TBM/docs gates | Config docs claimed 500 bots while template ships 1000/1200; code defaults drift 500/500/500/30; `AsyncTravelPartitions=1` active vs conf note "MUST keep 0"; `TortoiseBots.Observability` read but absent template; docs table pointed config/commands only at `verify_okf.py`; `verify_all.sh` hardcoded `python3` (WindowsApps stub); wiring checker split refs only on `/` so Windows `\` paths misclassified dead-tree files as live-missing | `verify_config_defaults.py` exit 1 with 4 DRIFTs; `verify_action_trigger_wiring.py` `live-missing=9` before separator fix; `conf/tortoise_bots.conf.dist:45`; `aiplayerbot.conf.dist.in:7893`; `ObservabilityEmitter.cpp:575`; `docs/server/configuration.md:43-55`; `verify_all.sh:9`; Git Bash `python3 --version` fails | High: crash-safety default conflict and red baseline gate hidden by docs; Windows validation aborts | Config rule: active template canonical, fallback equality both `AiPlayerbot.*`/`TortoiseBots.*`, commented examples equal fallback, prose not contradictory, template-only marked unused, big features off by default; `verify_all.sh` resolves `python3`→`python`/`PYTHON` and fails if none; docs-sync table names actual checkers; one-line path-separator normalization in wiring checker; baseline config drifts recorded as follow-up (not silently fixed in governance task) | Lead / AGENTS + configuration docs + tooling follow-up | `verify_all.sh` syntax; wiring `live-missing=0 dead-tree=9`; `verify_config_defaults.py` baseline failure captured; no config changed |
| `AGENTS.md`, `docs/PLANS.md`, `docs/AUDITS.md`, `docs/CHANGELOG_HISTORY.md` | OKF & tracking | Every commit including tracking commits must update history (self-referential); literal `?` timeline example vs actual em dash; stale HEAD `61e6256ba`/42 commits vs `7be147628`/43; ledger split by blank line; status vocabulary mismatch (`pending` vs fixed); stale duplicate-manifest claim | `AGENTS.md:119,123,128-132`; `PLANS.md:30-31`; `AUDITS.md:18,30,168`; `CHANGELOG_HISTORY.md:24-26,142-152`; `sync_history.py:329-360`; manifest 65/65 unique | High: recursive tracking and stale/incorrect register | Once-tracked rule: substantive changes tracked once; administrative tracking-only updates exempt (no ledger/timeline/self-SHA); timeline `### YYYY-MM-DD — Title` em dash, newest first, column-0 audit criticality bullet; fixed status/category vocabulary; verified component SHAs only in Linked commits; correct ledger blank line; `verify_policy_docs.py` checks manifest/layout/timelines/SHAs/ledger coverage | Lead / masters + verify_policy_docs | `test_verify_policy_docs.py` 19 tests (links/skills/duplicate manifest/header/section order/progress/SHA/candidate status/question-mark timeline/order/criticality/coded ID/current paragraph/ledger split/ledger SHA) |

### Disposition and verification status

- Implemented and committed: `e927b5d7f` — root `AGENTS.md` revision; supporting docs (`CONTRIBUTING.md`, `AGENTIC_GUIDELINES.md`, `README.md`, `docs/developers/{architecture,donor-hierarchy,host-api,vmangos-port,vmangos-port-issue}.md`, `docs/server/install.md`); six skills and six agent definitions under `.agents/`. `99b87ef9a` — `data/vmangos/manifest.json` (359 immutable entries); `tools/verify_migration_policy.py`, `tools/verify_policy_docs.py`, their negative-fixture tests; updated `tools/prepare_vmangos_migrations.py`/`tools/test_vmangos_port.py`; updated `tools/verify_penqle_host_contract.sh` and `tools/verify_all.sh` (also exports `PYTHONUTF8=1` before unit discovery so Windows cp1252 locale does not break UTF-8 fixture/SQL reads); one-line Windows path-separator fix in `tools/verify_action_trigger_wiring.py` (`ref.replace('\\','/').rsplit('/',1)[-1]`) so the baseline wiring gate stops reporting 9 false `live-missing` entries (now `live-missing=0 dead-tree=9`, dead-tree within the audited baseline); updated `tools/test_bot_revive_door_wiring.py` gate-text assertion to match the Python-resolver invocation (`-m unittest discover -s tools -p 'test_*.py'`).
- Independent review (16th DeepSeek worker, read-only) returned FAIL with actionable findings 1–14; all were addressed in the working tree: `--include-drafts` now rejects world delta and forbidden draft SQL and keeps immutable-manifest aggregate validation; `verify_all.sh` parses `--core`/`--core=`/`--host` and auto-detects verified workspace core; preflight now prints core HEAD/dirty/baseline drift; documented test commands use `unittest discover`; tracking timeline/plan counts/progress corrected; `docs/server/install.md` host-specific migration advice, original-host dirty status/table names, current `--host auto` default, donor ordering/numbering, architecture boundaries, skill typos and negative-fixture gaps fixed.
- Observed checks (source/doc only): OKF 65 nodes pass; policy docs pass; migration policy pass (359 manifest entries, 0 added/changed/removed/renamed, 10 cross-stream overlaps reported, snapshot SHA matches, core HEAD `2ae216115` dirty and differs from baseline `f75436b16` reported); preflight pass (35 staged, 3 skipped, core drift reported); 21 policy-doc tests pass; 14 migration-policy tests pass; 16 port tests pass; host contract active layout pass, original layout pass, wrong layout fails 1, missing `--core` exits 2; 359 module SQL SHA-256 identical to pre-edit baseline; wiring check on Windows now `live-missing=0 dead-tree=9` (exit 0 after filtering with `grep -E "^(queued=|known|skip)"`; raw script exits 1 only for the allowed dead-tree baseline notes).
- Not run/blocked: module/core builds, SQL/MariaDB execution, runtime/in-game tests, Docker/live server actions (not authorized for this governance task); baseline config defaults (`verify_config_defaults.py`) still reports 4 drifts — recorded as follow-up bug candidate, not fixed here; full `verify_all.sh` is expected to still stop at the pre-existing config-default gate and unrelated baseline Python units (Windows encoding failures fixed via `PYTHONUTF8=1`; remaining failures screened against baseline); active core is dirty/ahead of baseline; `tools/migration_index` in core is untracked.
- Provenance: policy/governance work only; no donor code imported, no source/SQL/config/core/reference changes. Evidence came from read-only repository files and read-only preflight/contract/unit commands.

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

### 2026-12-19 — Skipped TortoiseBots character migration compatibility audit
- Criticality: Medium
- Three baseline-skipped character migrations were checked against the VMaNGOS schema and live data. 20260916090000 uses valid columns but was a legacy untouched-character repair; 20261018120000 references non-existent playerBytes/playerBytes2 columns; 20261108120000 targets original-host migrations.Module/Hash columns absent on VMaNGOS. Neither old ledger cleanup nor original skipped files were edited; three VMaNGOS-compatible forward replacements were added and verified (disposable schema run + repack characters apply/register), with original skips preserved in the immutable manifest.

### 2026-12-19 — Governance, migration integrity and host compatibility policy audit
- Criticality: High
- Read-only discovery with 15 DeepSeek workers + lead; conflict register recorded in the governance audit section. Governance revision, skills/agents, immutable migration manifest/preflight hardening and policy/tracking/host-contract checkers are implemented in the working tree; independent review and final verification/commit pending. Source review and docs/policy checks only; no SQL, build, runtime, core, or config changes; 359 module SQL files SHA-256 unchanged.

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
