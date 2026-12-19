---
name: thread-performance-review
description: Review bot thread ownership, locking, lifetime, shutdown and hot-path performance with evidence instead of prescriptive mutex snippets.
---

# Thread, lifetime and performance review

Use `AGENTS.md` ("Concurrency, thread ownership and performance"), [`docs/developers/architecture.md`](../../../docs/developers/architecture.md), [`docs/developers/host-api.md`](../../../docs/developers/host-api.md), [`docs/developers/strategy-engine.md`](../../../docs/developers/strategy-engine.md), [`docs/server/settings/performance.md`](../../../docs/server/settings/performance.md). Read-only review is the default.

## Thread ownership map (verify actual code)

- World thread: module lifecycle, `BotManager` records/maps/AI updates/AI deletion, `OnWorldUpdate`, command/chat/packet drain, deferred self-removal drain, shutdown queue clear then worker stop/join then bot removal.
- Off-world hooks (map, AsyncPackets, ChannelBroadcaster): copy plain data keyed by raw GUID; no retained `Player*`/`WorldSession*`/`PlayerbotAI*`/`AiObjectContext*`; GUID re-resolved at world-thread drain; stale GUID dropped; queues bounded per key and ordered (shared sequence number where commands/chat/packets merge).
- Map-thread exceptions: only where core hook contract proves safety (e.g. `MapManager::Update` waits for map threads, mimic summary). Worker-pool prewarm runs only when the world thread blocks and no AI update/deletion runs; treat any unproven worker task touching AI state as unsafe.
- Never mutate another bot's `AiObjectContext` from unverified thread. Off-world `IsBot`/`IsRandomBot`/`FindBot` must use published/locked state; known risk to verify: `BotManager::m_botsMutex` covers reads but not every write/erase (report as bug candidate, do not silently modify in governance work).

## Review checklist

- [ ] Each shared mutable container has one documented owner and lock; every read/write/erase/pointer-returning lookup uses the same lock unless proven world-thread-only.
- [ ] Lock scope excludes callbacks, AI handlers, DB calls, host APIs and other locks; lock order documented; no lock inversion (e.g. storage lock across packet handling); `CheckedMutex` for non-recursive world-thread locks.
- [ ] Queues: batch swap/take under lock, release before callback, bounded per-key memory, preserve arrival order, drop/clear semantics on shutdown, reentrant enqueue safe. `std::queue::swap()` on `UpdateAI` is a donor example, not a requirement.
- [ ] `std::shared_mutex` only for genuinely read-mostly data with **all** writers synchronized; otherwise simple mutex.
- [ ] Reentrant bot removal/destruction deferred (`m_inBotUpdate`/RAII guard) and drained after loop; worker threads stop/join and queues clear before bot removal.
- [ ] Cross-thread lifecycle: simultaneous bots, reclaim, logout, map changes, shutdown, stale GUID/object references, ownership transitions; no raw pointer retained off owning thread.
- [ ] No DB access, world scan or strategy-graph rebuild per bot tick; startup caches one query/bounded pass per source table, O(1) keyed lookup, only when feature enabled; no per-row queries, nested table rescans or unbounded linear hot-path scans; expensive diagnostics opt-in.
- [ ] Performance claims measured: 30 s `BOTPERF` windows + `SLOWBOT` at fixed bot count/config; record `passUs`, `maxUs`, `turnLateAvgMs`, `turnLateMaxMs`, `usPerTurn`, `budgetHit`, `coreMs`, route/keepout counters (`passUs` excludes sweeps/drains) plus in-game smoke check. Never reduce activity / enable `ScaleBotActivity()` throttling to hide regressions.
- [ ] Compilation is not race proof: choose targeted tests (TSan race test, queue/backlog tests, lifetime fixtures), state what was not run.

## Output

Ownership table (container -> owner thread/lock -> exceptions), ranked findings with file:line evidence, source-vs-test evidence level, recommended properties/tests (negative fixtures: unlocked write/erase, lock held across callback, raw pointer escaping, shutdown-before-join, per-tick DB/scan), confidence/blockers.
