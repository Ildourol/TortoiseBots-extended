---
name: module-development-verification
description: Implement and verify TortoiseBots module changes with disjoint ownership, compatibility guards and the appropriate minimum verification gate and evidence.
---

# Module development and verification

Follow `AGENTS.md`; detailed rules live in `docs/developers/` and `docs/server/`. Read-only audits may use only the read-only parts below.

## Before editing

1. Confirm task authorization (maintainer local task or approved plan/audit entry) and read-only vs implementation scope. Never write core/reference checkouts or `Twow-Master-Changelog`.
2. Inspect `git status --short`, branch/HEAD/remotes, applicable `AGENTS.md`, skills and docs. Record pre-existing changes and never stage/reset/discard them.
3. For multi-file changes, give each concurrent worker strictly disjoint files and unique build/staging/DB/port ownership. Do not edit shared masters from workers.

## Module coding rules

- Keep the module optional and core bot-agnostic; host differences stay in `host/` adapters and `TORTOISEBOTS_VMANGOS_HOST` compatibility guards (`ai/botpch.h`, `ai/cmangos-compat-shim.h`, `host/`). Never add bot identity (`GetBot()/m_bot/sPlayerBotMgr/IsBot()`) or broaden core coupling. Module target C++17 only; core C++14.
- Typed packets: use `host/BotOpcode.h::HandleBotOpcode`/`AcknowledgeBotWorldport`; no raw `WorldPacket` to typed handlers; never hand-edit generated files.
- SQL: only direct `data/sql/world|character/*.sql`, `YYYYMMDDHHMMSS_<world|char>.sql`, no `DELIMITER`/`/*!*/` statements in module SQL, immutable applied migrations, `TB_COL_*` for host-varying columns, verify placeholder counts and replay safety. Run migration policy/preflight read-only before claiming compatibility.
- Config: active template value equals code fallback; commented examples show actual default; template-only keys marked unused; big features off by default; update docs and verify with `verify_config_defaults.py`/`verify_config_usage.py`.
- Commands/TBM: implement to owner spec, document names/aliases/intents/tokens; run `verify_command_docs.py` and surface/wiring checks.
- Performance/threads: no per-tick DB/world scan/strategy rebuild; bounded startup caches; explicit thread ownership and locks released before callbacks; see `thread-performance-review`.
- Comments: only non-obvious *why*; provenance/history in commits/docs. Check `git diff` for accidental removals (`-` lines) before commit.
- Keep changes coherent: one independently reviewable logical change per commit with related tests/docs; batch compatible minor DB fixes into a draft; donor series 1:1 with provenance.

## Verification gate matrix (smallest proof first)

| Change | Minimum evidence |
| :--- | :--- |
| Governance/docs | `python tools/verify_okf.py`, `python tools/verify_policy_docs.py`, `python tools/verify_migration_policy.py`, `python -B -m unittest discover -s tools -p "test_verify_policy_docs.py"`, `python -B -m unittest discover -s tools -p "test_verify_migration_policy.py"`, `python -B -m unittest discover -s tools -p test_vmangos_port.py`, `git diff --check`; no source/SQL/config/build changes |
| Commands/TBM | `verify_command_docs.py`, relevant wiring tests + `verify_okf.py` |
| Config | `verify_config_defaults.py`, `verify_config_usage.py`, their unit tests + `verify_okf.py` |
| Class AI | relevant standalone C++ policy tests, wiring tests, `verify_okf.py` |
| Module C++ | one cached build after batch coherent + relevant compile/link/targeted tests; never claim runtime from compile |
| Host seams/build gating | active-host contract (`verify_penqle_host_contract.sh --host auto` with verified `--core`), module-enabled, legacy-enabled and genuinely bot-free configurations, shared original-host path where supported |
| Typed packets/SQL contracts | host contract/build, typed fixture/tests, `TB_COL_*`/schema verification |
| SQL/migrations | read-only policy/preflight, disposable MariaDB fresh/upgrade/retry execution, effective state + ledger assertions (requires approval; not in docs tasks) |
| Persistence/lifecycle | controlled owned-alt add/follow/combat/dismiss/reclaim/save/logout/shutdown on disposable realm |
| Thread/performance | targeted queue/race/lifetime/TSan tests where available, measured `BOTPERF`/`SLOWBOT` and in-game smoke |
| History rewrite | recovery ref, old/new map, tree comparison, SQL checksum/SHA verification; explicit approval only |

## Build and runtime rules

- All Windows test builds/staging only under `C:\Users\Admin\AntigravityProfiles\Projects Twow\vmangos-test-builds\agent-builds\<task>` / `staging-<task>`; never inside repos or live `Server\`.
- No live restart/deploy, destructive Docker/DB, startup migration, ledger repair or download merely for validation. `../tortoise-docker`/`../tortoise-wow` are not verified checkouts; `scripts/sync-to-docker.sh` is optional-only.
- `verify_all.sh`: resolve working `python3` then `python` (`PYTHON` override); never silently skip required checks — pass `--core`/`TORTOISE_CORE` and `DBC_PATH` when relevant and record absent siblings as blockers.
- Record commands, environment, exit status, expected known failures (for example legacy `--core` contract check configuration-specific behavior) and distinguish source/doc, compile/link, SQL, startup and in-game evidence. Never invent results or claim a clean worktree if pre-existing changes remain.

## Output / handoff

Files changed (core vs module), new host hooks (and why; normally none without separate core approval), commands/tests run and exit codes, what was not run, runtime evidence, open issues/blockers, commits/tracking updates and provenance (donor repo+SHA if applicable).
