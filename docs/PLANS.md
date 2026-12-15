---
id: plans
title: Master Implementation & Remediation Plans
category: developers
summary: Single unified master file tracking all implementation, import, and remediation plans for TortoiseBots-extended.
tags: [plans, roadmap, performance, bugfixes]
---

# TortoiseBots-Extended — Master Implementation & Remediation Plans

> **Plan Policy:** All implementation, import, and remediation plans for `TortoiseBots-extended` are maintained in this single unified master file. **Never** create separate `.md` files for individual plans.
> **Read-Only Reference Flag:** `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\tortoise-wow-original-dev` is strictly read-only — zero Turtle WoW custom spells, talents, items, or policies are altered.

---

## Plan Status Overview

| Plan / Stage | Status | Scope | Notes |
| :--- | :--- | :--- | :--- |
| **Stage B** — TortoiseBots Crash, BG & Gameplay Fixes | **DONE** | `TortoiseBots-extended` (Items 7–13) | Applied, built, and deployed (`c17d7661f`) |
| **Stage C** — TortoiseBots Performance & Zero-Alloc | **DONE** | `TortoiseBots-extended` (Items 14–20) | Applied, built, and deployed (`c17d7661f`) |
| **Stage D** — TortoiseBots Build Isolation & CMake Hygiene | **IN PROGRESS** | `TortoiseBots-extended` (`C1` DONE; `M8` PENDING) | `C1` fixed, built & verified live (`2026-12-15`) |
| **Stage E** — ComfyCraft Audit Fixes & Backlog | **DONE** | `TortoiseBots-extended` (Items 23–26; Backlog 27) | Code, SQL, docs & preflight verified (`2026-12-15`) |

---

## Stage B — TortoiseBots Crash, BG & Gameplay Fixes (`DONE`)

7. **`CheckMountStateAction.cpp` (`85f03fed4`):** Null-check `AllianceflagStand` / `HordeflagStand` before `IsWithinDistInMap` in `CanMountInBg()`.
8. **`DruidTriggers.h` & `RogueTriggers.h` (`697c48d30`, `edc0c0223`):** Guard `target->IsInWorld() && target->GetMapId() == bot->GetMapId()` before dereferencing stealth targets.
9. **`BattleGroundTactics.cpp` (`de4923aca`, `f86c51434`):** AV `captainDead` objective reset in `check objective` + `startNewPathFree` reverse direction based on distance to objective.
10. **`BattleGroundTacticsAV.cpp` & `BattlegroundStrategy.cpp` (`c37c7481f`, `ab9ea2373`):** `getDefendersCount(..., 30.0f, true)` + skip own-faction AV banners & single-bot ninja-cap election + `"bg check flag"` in `AlteracStrategy::InitCombatTriggers`.
11. **`MovementActions.cpp` & `Stances.cpp` (`3ee50db95`, `98b2651c9`, `9ade32e10`):** Remove redundant `+ obj->getOrientation()` in `ChaseTo`, symmetric `[angle - PI/4, angle + PI/4]` melee spread, and `TurnBackStance` centroid `atan2`.
12. **`UseConsumableAction.cpp` (`21a264cc2`):** Check `knownFlaskAuras` before `ITEM_SUBCLASS_FLASK` so Vanilla/Turtle flasks with `SubClass == 0` are classified properly.
13. **`UseItemAction.cpp` (`6012fa7e7`), `GenericSpellActions.h/.cpp` & `CureTriggers.h` (`e52e28a45`):** `GetDistance3dToCenter(go)` + direct `gameObject->Use(bot)` for portals/objects; `CurePartyMemberAction::GetTarget()` validation/reset & `PartyMemberNeedCureTrigger` `checkInterval = 1`.

---

## Stage C — TortoiseBots Performance & Zero-Alloc Optimizations (`DONE`)

14. **`Engine.cpp` & `Action.h`:** Zero-alloc `PushAgain` (reuse `ActionNode*`), zero-alloc `MultiplyAndPush(std::vector<NextAction> const&)`, remove dead `actionName`, and return `const std::string&` from `ActionNode::getName()`.
15. **`Engine.h` & `Engine.cpp`:** Cache `manual bool`/`manual int` `Value` pointers for `force rebuff` and cache `defaultActionsCache` in `Engine::Init()`.
16. **`AiObjectContext.h` & `NamedObjectContext.h`:** Replace `std::ostringstream` / `std::stringstream` with stack-buffered `std::to_chars`.
17. **`NamedObjectContext.h`:** Switch `NamedObjectContext::created` to `std::unordered_map`, `NamedObjectContextList::contexts` to `std::vector`, and add flat `lookupCache`.
18. **`ValueMacros.h` + hot callers:** Add `AI_VALUE_REF` / `AI_VALUE2_REF` / `PAI_VALUE_REF` / `PAI_VALUE2_REF` and migrate hot read-only callers (`PlayerbotAI.cpp`, `AttackerCountValues.cpp`, `MovementActions.cpp`).
19. **`PlayerbotAIPackets.cpp` & `Engine.cpp`:** Lock-free `handlers.find(opcode)` fast-reject before `m_botPacketMutex` in `AddPacket()`, and `Engine::LogAction()` early-out before `vsnprintf`.
20. **`TravelValues.cpp/.h`, `MaintenanceValues.h`, `NearestUnitsValue.h`, `ItemCountValue.cpp`:** `static const` `gatheringSkills`, interval tuning (`CanSell`/`CanAHSell`/`NeedTravel`/`NearestUnits`), and `ItemCountValue` sharing `AI_VALUE2_REF(..., "inventory items", ...)`.


---

## Stage D — TortoiseBots Build Isolation & CMake Hygiene (`IN PROGRESS`)

> **Status:** `C1` fixed, built, and verified (`2026-12-15`). `M8` remains `PENDING`.

21. **`C1` (`DONE`) — Isolate `TortoiseBots` from the shared `modules` CMake target (`TortoiseBots.cmake:401-438`):** Stop applying `cxx_std_17`, `MANGOSBOT_ZERO=1`/`CMANGOS=1`, and `target_precompile_headers(... botpch.h)` (which force-includes `cmangos-compat-shim.h`) to the shared `modules` library target. Give `TortoiseBots` its own isolated `STATIC` library target linked into `modules` / `mangosd` so `mod-twow-*` modules are not polluted.
22. **`M8` — Remove duplicate & stale paths in `TortoiseBots.cmake` (`TortoiseBots.cmake:282-283,475-476`):** Remove duplicate `commands/BotCommandContext.cpp` entry and non-existent `${CMAKE_SOURCE_DIR}/src/game/MapNodes` and `${CMAKE_SOURCE_DIR}/src/game/Protocol` include directories.

---

## Stage E — ComfyCraft Audit Fixes & Backlog (`DONE`)

23. **Warrior Charge Movement Guard (`PlayerbotAI.h/.cpp`, `MovementActions.cpp`; donor `dbba0e7e657e11891a33fcd711b1d7519b9c7bae`):** Add `PlayerbotAI::IsCharging()` checking `!bot->IsStopped()` and active symbolic `CHARGE_MOTION_TYPE` (declared in both VMaNGOS and native Turtle `MotionMaster.h`), kept separate from `CanMove()` so `UpdateAI` does not call `StopMoving()`, guard `MoveTo2()`, `Follow()`, and `ChaseTo()` ahead of any path/spline/stop side effects, and preserve legacy `EFFECT_MOTION_TYPE` handling at the existing `ChaseTo()` `MoveChase` fallback.
24. **Single-Target Harmful Damage/DoT Per-Effect Immunity (`PlayerbotAISpells.cpp`; donor `4ef215be823f93589d5a2b5ac6490891f30e5e22`):** Keep existing healing/non-damage per-effect checks, whole-spell `IsImmuneToDamage`/`IsImmuneToSpell` checks, and `GenericSpellActions.cpp` unchanged; extend per-effect `IsImmuneToSpellEffect` only for wholly immune single-target harmful direct-damage/DoT spells (excluding AoE/chain via `IsAreaOfEffectSpell()` and `EffectChainTarget > 1`, ignoring purely self-targeted `TARGET_UNIT_CASTER` effects, and honoring `effectMask`). Preserves partial-effect spells (e.g., Frostbolt on a snare-immune boss); note Serpent Sting on mechanicals is already covered by stock core whole-spell poison dispel immunity in `Unit::IsImmuneToSpell`.
25. **Warrior/Rogue Ranged DPS Weights (`data/sql/world/20261215230000_world.sql`; donor `dbba0e7e657e11891a33fcd711b1d7519b9c7bae`):** Non-destructive, idempotent world migration inserting default `rgddps = 7` (Warrior specs `1, 2, 3`) and `rgddps = 5` (Rogue specs `10, 11, 12`) only when the matching `(id, name, class)` row exists in `ai_playerbot_weightscales` and no `rgddps` row already exists in `ai_playerbot_weightscale_data` (no unique key; uses `WHERE NOT EXISTS`, preserving custom values). Previously generated ranged candidate pools refresh on the existing regenerable-cache rebuild process (`AiPlayerbot.GenerateItemCaches = 1`); live stat scoring applies immediately on restart. Apply `data/sql/world/20261215230000_world.sql` standalone via the realm's existing world SQL procedure after confirming matching seeded specs (`tools/prepare_vmangos_migrations.py` handles preflight and character SQL staging only; VMaNGOS native module SQL auto-updater is intentionally absent).
26. **Equipment candidates and wand policy (`RandomItemMgr.cpp`, `WandPolicy.h`; gear donor `f96226e`):**
    - **Verified & Fixed:** Exclude `ITEM_CLASS_ARMOR` + `ITEM_SUBCLASS_ARMOR_MISC` items with weapon `InventoryType` (`INVTYPE_WEAPON`, `INVTYPE_2HWEAPON`, `INVTYPE_WEAPONMAINHAND`, `INVTYPE_WEAPONOFFHAND`, e.g. item `7009`) in `IsRandomGearCandidate()`, `CanEquipItemNew()`, and persisted `BuildEquipCache()` load (using `sObjectMgr.GetItemPrototype(itemId)` so missing-prototype rows and deliberate `INVTYPE_HOLDABLE`/shields are preserved).
    - **Evaluated & Already Covered:** Reactive wand stop for urgent heals is already handled by `WandPolicy.h` (`HealerWandAllowed`, `StopWandAction`, `ShootSleepMs`) and `PriestStrategy` (`"wand blocks cast"` / `"healer wand not allowed"` at `ACTION_CRITICAL_HEAL + 4`).
27. **Backlog (Out of Scope for Current Batch):** Optional large healer positioning and equipment/item cache architecture changes from donor remain deferred as future backlog items.
