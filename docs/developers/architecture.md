---
id: developers-architecture
title: Architecture Invariants & Core Boundaries
category: developers
summary: Non-negotiable architectural rules governing TortoiseBots modularity, headless sessions, host compatibility and zero core coupling.
tags: [architecture, invariants, core, headless, modularity]
relates_to:
  - developers-strategy-engine
  - developers-donor-hierarchy
  - developers-host-api
---

# Architecture Invariants & Core Boundaries

TortoiseBots adheres to strict architectural rules to prevent the severe code coupling that crippled earlier PlayerBots implementations. The active VMaNGOS host is `Ildourol/core` (`...\Turtle wow core\core`); the original Turtle host (`tortoise-wow-original-dev`, read-only AGPL-3.0 reference) remains a supported compatibility target for shared paths. See [vmangos-port.md](vmangos-port.md) for host roles and build matrix.

## Architectural Boundaries

```mermaid
flowchart TD
    subgraph Host ["Active VMaNGOS Host (Ildourol/core)"]
        World["World Server Tick (World::Update)"]
        HeadlessMgr["HeadlessSessionMgr (SessionTransport::Headless)"]
        Sessions["WorldSessions"]
        World --> HeadlessMgr
        HeadlessMgr --> Sessions
    end

    subgraph Module ["TortoiseBots Module (modules/TortoiseBots)"]
        BotMgr["BotManager (Lifecycle & Records)"]
        Adapters["Host Adapters (BotSessionAdapter / BotPlayerAdapter / BotOpcode.h)"]
        Engine["Strategy Engine (AiObjectContext / PlayerbotAI)"]
        BotMgr --> Adapters
        Adapters <--> HeadlessMgr
        BotMgr --> Engine
    end

    subgraph Client ["Client Interface"]
        TBM["TortoiseBotsManager Addon (separate addon repo; TBM prefix)"]
        TBM -- "TBM<verb> addon messages" --> World
        Sessions -- "TBM: responses" --> TBM
    end
```

## The 4 Core Invariants

| Invariant | Architectural Principle | Violations to Prevent | Enforcement Mechanism |
| :--- | :--- | :--- | :--- |
| **1. 100% Modular Native C++** | Module lives entirely in `modules/TortoiseBots/`. | Direct core edits, mandatory module dependencies. | Active-host CMake matrix: bot-free (`-DMODULES=disabled -DBUILD_PLAYERBOTS=OFF`), module static, all-modules; legacy compatibility separate. |
| **2. Zero Core Coupling** | Core server contains zero bot AI or TortoiseBots state. | `WorldSession::GetBot()`, `Player::m_bot`, `if (IsBot())`, `!GetSocket()` identity. | `tools/verify_penqle_host_contract.sh --core <checkout> --host auto`; active preflight; coupling audits inspect matches. |
| **3. Generic Headless Sessions** | Bots use standard `WorldSession` with `SessionTransport::Headless`. | Custom socket subclasses, bypassing network auth. | Headless checks, Human Reclaim protocol, host contract. |
| **4. Narrow Host Boundary** | All host interaction passes through explicit adapters in `host/`. | Direct header pollution, leaking module types into core, bot branches in packet handlers. | `tools/verify_penqle_host_contract.sh`, typed `HandleBotOpcode`, `runtime/CoreSqlColumns.h`. |

---

## Detailed Invariant Specifications

### 1. 100% Modular Native C++ Module
The active host (`Ildourol/core`) must compile and run with TortoiseBots disabled and with no bot system (`-DMODULES=disabled -DBUILD_PLAYERBOTS=OFF`), and TortoiseBots lives entirely inside `modules/TortoiseBots/`. The active host still carries stock legacy VMaNGOS PlayerBots behind `#ifdef BUILD_PLAYERBOTS` in shared files; those blocks are not TortoiseBots coupling, must not be removed from this repository, and must not be relied on (keep `RandomBot.Enable`, `BattleBot.AutoJoin`, `AHBot.Enable` off in tests). Never combine `BUILD_PLAYERBOTS=ON` with TortoiseBots (configure fails by design). Module target requests C++17 per target; core is C++14 — never leak module compiler flags globally. See [vmangos-port.md](vmangos-port.md) for the full matrix.

### 2. Zero Core Coupling (No `GetBot()` or `m_bot`)
Direct bot references are never introduced into normal core engine code:
* No `WorldSession::GetBot()`/`SetBot()`/`Player::m_bot`/`sPlayerBotMgr`/`PlayerBotEntry` in TortoiseBots paths.
* No scattered `if (IsBot())` checks in core combat, movement or spell systems; never use `!GetSocket()` as bot identity.
* All bot state, AI decision engines, strategies and inventories are owned exclusively by the `TortoiseBots` module.
* A source-wide legacy scan applies to the original Turtle host layout; active-host checks use explicit contract tokens and tolerate pre-existing `#ifdef BUILD_PLAYERBOTS` stock code while rejecting new TortoiseBots coupling.

### 3. Generic Headless Sessions (`SessionTransport::Headless`)
Bot sessions are standard `WorldSession` instances backed by `SessionTransport::Headless`, never socket subclasses:
* One account: at most one Network session plus any number of character-GUID-keyed Headless sessions; duplicate starts for the same character are rejected. Active VMaNGOS `HeadlessSessionMgr` has no pdump character lock (`CharacterLocked` is compatibility-only); original Turtle host has `IsCharacterLocked`.
* **Human Reclaim Always Wins:** a Network session for the same character takes precedence; the core tears down the Headless session only after proving entry/transport/character/account identity, then the module releases/rebinds its record/AI.
* Headless sessions never manipulate `LoginDatabase` online account status, preserving normal network authentication boundaries. Preserve logon-yield/GUID-preemption, pending login cancellation, logout and shutdown protections. Actions whose caller reads resulting state in the same tick stay synchronous; only cross-thread input/chat/packets queue to the world-tick drain (at most one tick later, arrival order preserved).
* Do not claim an unimplemented 5-second out-of-world recovery: neither the active nor original `HeadlessSessionMgr`/`WorldSession` showed one in source review.

### 4. Narrow, Centralized Host Boundary
All interaction between the module and host passes through explicit adapters in `host/` (full boundary: [host-api.md](host-api.md)):
* `BotHostAdapter`: startup, shutdown and world-tick entry (`WorldScript` `OnUpdate`) driving `BotManager`/AI updates. The world-tick entry returns before updating module services when `AiPlayerbot.Enabled = 0` (also when no config file is found), leaving disabled services inert.
* `BotSessionAdapter`: headless session allocation and termination via `World::StartHeadlessSession`/`StopHeadlessSession`/`GetHeadlessSessionState`.
* `BotPacketAdapter`: packet routing/interception; off-world hooks copy GUID-keyed packets/chat and the world-tick drain re-resolves the owner.
* `BotAddonAdapter`: addon-message entry (`PLAYERHOOK_ON_ADDON_MESSAGE`, `TBM` prefix) forwarding to the single `.bot` command entry.
* `BotChatAdapter`: chat-command entry (`AllCommandScript` for `.bot`) and queued player-command drain.
* `BotPlayerAdapter`/other script adapters: standard `Player` APIs, managed-bot hooks, lifecycle/reclaim attachment.

Threading/lifetime: module and bot AI state is touched on the world thread (exceptions only where the core hook contract proves safety: map-thread end-of-update where `MapManager::Update` waits for map threads; worker-pool prewarm phase while the world thread blocks and no AI update/deletion runs). Player `.bot`/`TBM` commands and packets arriving on map or AsyncPackets threads are queued as `(requester/bot guid, text/packet copy)` — never raw pointers — and drained on the world tick before bot update (also with AI disabled). Runtime details live in [docs/developers/host-api.md](host-api.md).

## Optional raid boss observations

`RaidBossDiagnostics` uses existing unit-update and packet-send hooks to record engaged raid bosses when explicitly enabled. The synchronous combat opcode is observed on its owning map/world thread; asynchronous handling remains deferred. No player, creature or AI pointer is retained. Per-instance throttle metadata is mutex-protected, and threat lists are read only when a snapshot is due. Health fields are samples/estimates, not post-damage guarantees. See [the host contract](host-api.md#raid-boss-diagnostics-module-only).

## Related Player-Facing Boundaries

- **Summon Sequencing:** Re-binding the master occurs before follow movement is resumed to guarantee ownership cannot be hijacked during a teleport transition.
- **Out-of-AH Inventory Queries:** Bots check their inventory values using cached vendor and pricing models rather than sending world-wide auction queries.

## Policy headers by domain

Pure decision rules live in `*Policy.h` headers grouped by domain: `ai/playerbot/policy/<domain>/` for bot-AI rules (combat, pull, raid, dungeon, travel, heal, loot, quest, gear, class, rpg) and `runtime/policy/<domain>/` for lifecycle/service rules (pvp, hire, ah, pet, class, provision, infra, lfg). Headers use paths relative to existing include roots so no new include directory is needed. New core seams require owner approval and a separate core task: prove the behavior cannot live in the module, no existing generic hook exposes it, the seam is generic (not a bot special case), state both-host impact, and add contract/fixture tests.
