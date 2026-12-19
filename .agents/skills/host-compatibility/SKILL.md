---
name: host-compatibility
description: Maintain TortoiseBots host adapters, typed packets, session lifecycle and build-gating for both the active VMaNGOS host and the original Turtle host.
---

# Host compatibility

Use `AGENTS.md` and [`docs/developers/host-api.md`](../../../docs/developers/host-api.md) as the contract. This skill is procedural.

## Host identity (never conflate)

| Role | Checkout | Layout / key facts |
| :--- | :--- | :--- |
| Active VMaNGOS host | `...\Turtle wow core\core` (`Ildourol/core`, `main`, read-only for module tasks) | `src/game/Server/SessionTransport.h`, `src/game/Server/HeadlessSessionMgr.h` (no pdump lock; `CharacterLocked` is compatibility-only), `src/game/Server/WorldSession.h`, `src/game/CollectionMgr.h`, `Handlers/CharacterCreation.h`, `LFT/LFTMgr.h`, `Battlegrounds/BattleGroundMgr.h`, `modules/CMakeLists.txt` phases `DISCOVERY`/`POST_TARGETS`; legacy VMaNGOS PlayerBots remain under `#ifdef BUILD_PLAYERBOTS` in shared files; no 5-second out-of-world reaper was found in `HeadlessSessionMgr`/`WorldSession` (do not claim it). |
| Original Turtle host | `...\Turtle wow core\tortoise-wow-original-dev` (read-only, AGPL-3.0) | `src/game/SessionTransport.h`, `src/game/HeadlessSessionMgr.h`, `src/game/WorldSession.h` directly under `src/game/`; has `IsCharacterLocked`; `verify_penqle_host_contract.sh --host original` applies here. |

## Procedures

1. **Preflight both layouts read-only.**
   - Active host: `python tools/prepare_vmangos_migrations.py --core <active-core>` (checks host CONTRACT tokens plus snapshot/migration fingerprints; reports baseline revision drift and dirty-state separately without hiding them).
   - Host contract: `bash tools/verify_penqle_host_contract.sh --core <checkout> --host auto` (auto-detects active `Server/` layout vs original layout and fails closed when `--core` is absent or a requested layout is wrong).
2. **Build matrix (verify CMake options first; Windows builds only under `vmangos-test-builds\agent-builds\<task>`):**
   - Bot-free: `-DMODULES=disabled -DBUILD_PLAYERBOTS=OFF` (or `-DMODULE_TORTOISEBOTS=disabled -DBUILD_PLAYERBOTS=OFF`).
   - TortoiseBots static only: `-G "Visual Studio 17 2022" -A x64 -DMODULES=disabled -DMODULE_TORTOISEBOTS=static -DBUILD_PLAYERBOTS=OFF -DTORTOISEBOTS_DASHBOARD_DOWNLOAD=OFF -DENABLE_CPPTRACE=OFF`.
   - All modules static: `-DMODULES=static -DMODULE_TORTOISEBOTS=static` with the same OFF flags.
   - Legacy bots compatibility only: `-DMODULES=disabled -DMODULE_TORTOISEBOTS=disabled -DBUILD_PLAYERBOTS=ON` (keep RandomBot/BattleBot/AHBot disabled in test config); this is not a bot-free proof.
   - Never combine `BUILD_PLAYERBOTS=ON` with TortoiseBots (configure fails by design). Core is C++14; module target requests C++17 per target only.
3. **Typed packets and SQL columns.**
   - Decode typed handlers only via `host/BotOpcode.h::HandleBotOpcode` / `AcknowledgeBotWorldport`; never raw `WorldPacket` to a typed handler and never hand-edit generated handlers. Do not reintroduce donor-only `vmangos-compat/VmangosSessionHandlers.h` or `gen_session_handlers.py` into Extended without approval, tracked generated file, recorded core SHA and deterministic `--check`.
   - Use `runtime/CoreSqlColumns.h` (`TB_COL_*`) for host-varying columns; no new duplicated `#ifdef` column literals. Active VMaNGOS treats unknown columns/tables (`ER_BAD_FIELD_ERROR`/`ER_NO_SUCH_TABLE`) as runtime assertions, not compile errors.
4. **Lifecycle and seams.**
   - Keep module implementation first, then existing `ScriptMgr`/lifecycle hook, then a minimal generic core seam only with separate core authorization/owner approval, both-host impact analysis, contract tests and proposed core task.
   - Preserve logon yield, GUID preemption, `ReclaimForNetwork`, pending login cancellation, logout/shutdown and synchronous same-tick actions. Never use `GetBot()`/`m_bot`/`sPlayerBotMgr`/`IsBot()` or `!GetSocket()` as bot identity; active-host shared legacy blocks are not TortoiseBots coupling and must not be deleted from this repository.
5. **Evidence to return:** active core SHA + dirty state, module SHA, build directory, CMake cache keys (`MODULES`, `MODULE_TORTOISEBOTS`, `BUILD_PLAYERBOTS`, `TORTOISEBOTS_DASHBOARD_DOWNLOAD`), generated loader module count, host contract command/exit, compile/link command/exit, and what was not run.

## Escalate / stop

Stop on policy conflict, missing approved build/staging root, dirty or mismatched host revision needing a decision, or any core edit request. Report minimal seam, dependencies, expected tests and separate core task instead of editing core or reference checkouts.
