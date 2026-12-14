# TortoiseBots-Extended — Change & Import History

> **Read-Only Reference Flag:** `C:\Users\Admin\AntigravityProfiles\Projects Twow\Turtle wow core\tortoise-wow-original-dev` is strictly read-only. All Turtle WoW custom spells, talents, items, and policies (`PetSpellRankPolicy.h`, `CcMarkHoldPolicy.h`, `Polymorph: Turtle`/`Pig`, etc.) were preserved untouched.

---

## 2026-12-14 — Multi-Account Audit, Bugfix Imports & Performance/Multithreading Overhaul

### 1. Critical Crash, Freeze & Gameplay Fixes (from `vmangos-ileboi-playerbots`)
- **`a154fc5c6` — Equipment Sorting Crash Fix:** Filtered null `ItemPrototype` entries before sorting and computed stat-weight comparisons in `uint64` in `ai/playerbot/PlayerbotFactory.cpp`.
- **`1819fbcd8` — Sell Action Null/Session/World Guard:** Added `bot`, `item`, `item->GetProto()`, `session`, `session->GetPlayer() == bot`, and `bot->IsInWorld()` guards in `ai/playerbot/strategy/actions/SellAction.cpp`.
- **`37284a538` — Queued `do` Commands, Staggered `equip upgrades` & `chatCommands` Mutex:** Added `m_chatQueuesMutex` in `ai/playerbot/PlayerbotAI.h` and `ai/playerbot/PlayerbotAI.cpp`, queued `d`/`do` as `__pb_do `, and staggered group `equip upgrades` in batches of 4/sec.
- **`64a3f2199` — Channeled / Item Spell Cast AI Delay Fix:** Checked `CURRENT_CHANNELED_SPELL` fallback and `SPELL_STATE_PREPARING || SPELL_STATE_CASTING` in `PlayerbotAI::UpdateAI`.
- **`5435edf66` — Item-Cheat Trigger Flag:** Passed `usingItemCheat` into `BotUseItemSpell` in `ai/playerbot/strategy/actions/UseItemAction.cpp`.
- **`fa0d02b83` — Drink & Regen Improvements:** Returned `true` after `StopMoving()` in `DrinkAction::Execute`, blocked healer drinking when self or heal target is at critical HP in `ai/playerbot/strategy/actions/UseItemAction.h`, and added `"low mana"` -> `"drink"` trigger in `ai/playerbot/strategy/generic/UseFoodStrategy.cpp`.
- **`bca6638ed` — AV Tower Path & Banner Cast Fix:** Enabled `vPath_AV_TowerPoint_Bottom_to_Tower_Point_Flag` in `ai/playerbot/strategy/actions/BattleGroundTactics.cpp` and switched `CheckFlagAv()` to `ai->CastSpell(SPELL_CAPTURE_BANNER, go)` in `ai/playerbot/strategy/actions/BattleGroundTacticsAV.cpp`.
- **`5d6e79803` — Flee Retreat Spline Guard:** Preserved `lastFlee` cooldown and active `DISTANCING_MOTION_TYPE` / `POINT_MOTION_TYPE` retreat splines in `ai/playerbot/strategy/actions/MovementActions.cpp`.
- **`bebe8b282` — Behind Stance Tanking Fix:** Prevented `BehindStance` from spinning when a non-player target is attacking the bot (`ai/playerbot/strategy/values/Stances.cpp`).
- **`e4d01b08b` — Reliable Resurrect Acceptance:** Updated `ai/playerbot/strategy/actions/AcceptResurrectAction.h` and `ai/playerbot/strategy/generic/DeadStrategy.cpp`.
- **`9eedca13c` — Paladin Raid Blessing Combat Triggers:** Updated `PaladinBlessingRaidStrategy::InitCombatTriggers` to use `"raid ..."` actions in `ai/playerbot/strategy/paladin/PaladinStrategy.cpp`.
- **`711f7a27b` — Preserve Strategies on Leadership Pass:** Switched to `ai->Reset(true)` and `"reset"` in `ai/playerbot/strategy/actions/PassLeadershipToMasterAction.h` and `ai/playerbot/strategy/generic/WorldPacketHandlerStrategy.cpp`.
- **`868cc9977` — Reaction Strategy DB Persistence:** Added `sPlayerbotDbStore.Save(ai)` in `ChangeReactionStrategyAction::Execute` (`ai/playerbot/strategy/actions/ChangeStrategyAction.cpp`).

### 2. New Tactical Features
- **`c0da8fce8` — `auto` Stance (Default):** Added `AutoStance` (`tank` for tanks, `near` for healers/ranged, `behind` for melee DPS) as the default stance in `ai/playerbot/strategy/values/Stances.cpp`.
- **`36447aafa` — `focus heal ++Name` (Strict Focus Heal Mode):** Added `"strict focus heal"` in `ai/playerbot/strategy/values/ValueContext.h`, `++Name` strict parsing in `ai/playerbot/strategy/actions/ValueActions.cpp`, `quietSeat` gating in `ai/playerbot/strategy/values/PartyMemberToHeal.cpp`, and `IsStrictFocusHealTargetAllowed()` in `ai/playerbot/strategy/actions/GenericSpellActions.h` / `GenericSpellActions.cpp`.
- **`abdb3bf8e` — Multi-Mark `rti` & `rti cc` Priority Chains:** Extended `ai/playerbot/strategy/values/FocusMarkPolicy.h`, `ai/playerbot/strategy/values/RtiTargetValue.h`, and `ai/playerbot/strategy/values/TargetValue.cpp` to support comma-separated mark priority chains (e.g., `cross,square`) while preserving `TortoiseBots-extended`'s pre-pull, Skull-fallback, and CC-protection rules.

### 3. Performance & Multithreading Optimizations
- **`FleeManager` Ring & Threat Optimization:** Fixed `calculatePossibleDestinations` to step `dist` instead of repeating `maxAllowedDistance`, pre-resolved `ai`, `terrain`, `checkEdges`, and `threatUnits` once, and ordered checks cheapest-first (`ai/playerbot/FleeManager.h`, `ai/playerbot/FleeManager.cpp`).
- **`PlayerbotAIStorage` `std::shared_mutex` & O(1) Removal:** Switched from `std::mutex` to `std::shared_mutex` (Windows SRWLOCK) and made `RemoveAI` O(1) in `runtime/PlayerbotAIStorage.h` / `runtime/PlayerbotAIStorage.cpp`; passed `ai` into `PossibleTargetsValue::IsValid` (`ai/playerbot/strategy/values/PossibleTargetsValue.h` / `.cpp`).
- **Aura & Spellbook Lookup Fast Paths:** Returned `std::vector<uint32> const&` from `ChatHelper::SpellIds` (`ai/playerbot/ChatHelper.h` / `.cpp`), fixed null `aura->GetHolder()` dereference at `PlayerbotAISpells.cpp:216`, replaced 200-bucket aura scans with `GetSpellAuraHolderBounds` in `ai/playerbot/PlayerbotAISpells.cpp`, and probed `PlayerSpellMap::find` directly in `ai/playerbot/strategy/values/SpellIdValue.cpp`.
- **Action `Queue` Vectorization:** Replaced `std::list<ActionBasket*>` with `std::vector<ActionBasket*>` and O(1) swap-and-pop in `ai/playerbot/strategy/Queue.h` / `ai/playerbot/strategy/Queue.cpp`.
- **Travel & WorldPosition Hotspots:** Fixed double `GetArea()` call in `ai/playerbot/WorldPosition.cpp`, short-circuited 40-step direct navmesh probes on >300yd same-map travel in `ai/playerbot/TravelNode.cpp`, fixed `AsyncGuidPosition::areaFlag` type (`uint16`) in `ai/playerbot/GuidPosition.h`, and pre-warmed/locked `TravelMgr::areaLevels` in `ai/playerbot/TravelMgr.h` / `ai/playerbot/TravelMgr.cpp`.
- **Thread-Safety & Parallel Per-Map Spatial Pre-Pass:**
  - Protected `SharedObjectContext` (`ai/playerbot/strategy/values/SharedValueContext.h`), `KeepoutSnapshotCache` (`PossibleTargetsValue.cpp`), and `MasterBotView` (`runtime/WorldThreadQueue.h` with `std::shared_mutex`).
  - Added `m_masterViewDirty` in `runtime/BotManager.h` / `runtime/BotManager.cpp` so `PublishMasterView()` only rebuilds on topology changes.
  - Reused `m_playerGuids`/`m_poolGuids`, removed duplicate `FindPlayerNotInWorld` lookups, and added `BotWorkerPool` in `runtime/BotManager.h` / `runtime/BotManager.cpp` to pre-warm spatial caches (`possible targets`, `possible triggers`, `nearest npcs`) in parallel across disjoint `(mapId, instanceId)` buckets.
  - Throttled per-tick durability repair scans (5s) and ammo refill checks (3s) in `ai/playerbot/PlayerbotAI.h` / `ai/playerbot/PlayerbotAI.cpp`.
- **Agent Rules:** Updated `AGENTS.md` to enforce `tortoise-wow-original-dev` as a read-only custom-content reference flag.

### 4. Batch 2 Bugfixes, Class/BG Fixes & Zero-Alloc Engine Optimizations
- **`85f03fed4` — BG WSG Flag-Stand Null Guard:** Added null checks for `AllianceflagStand` and `HordeflagStand` in `CheckMountStateAction::CanMountInBg()` (`ai/playerbot/strategy/actions/CheckMountStateAction.cpp`).
- **`697c48d30` / `edc0c0223` — Druid & Rogue Stealth Target Guards:** Added `target->IsInWorld() && target->GetMapId() == bot->GetMapId()` guards in `ai/playerbot/strategy/druid/DruidTriggers.h` and `ai/playerbot/strategy/rogue/RogueTriggers.h`.
- **`c37c7481f` / `ab9ea2373` — AV Assault & Single-Bot Ninja-Cap:** Updated `getDefendersCount(..., 30.0f, true)`, added lowest-GUID single-capturer election in `CheckFlagAv()` (`ai/playerbot/strategy/actions/BattleGroundTacticsAV.cpp`), and added `"bg check flag"` (`ACTION_INTERRUPT`) to `AlteracStrategy::InitCombatTriggers` (`ai/playerbot/strategy/generic/BattlegroundStrategy.cpp`).
- **`3ee50db95` / `98b2651c9` / `9ade32e10` — Stance Geometry & Chase Orientation:** Removed redundant `+ obj->getOrientation()` in `ChaseTo` (`ai/playerbot/strategy/actions/MovementActions.cpp`), switched `TurnBackStance` to centroid `GetAngle(centerX, centerY)`, and made `NearStance`/`BehindStance` spread symmetric across `[angle - PI/4, angle + PI/4]` (`ai/playerbot/strategy/values/Stances.cpp`).
- **`21a264cc2` — Vanilla/Turtle Flask Classification:** Checked `knownFlaskAuras` before `ITEM_SUBCLASS_FLASK` in `ai/playerbot/strategy/actions/UseConsumableAction.cpp`.
- **`6012fa7e7` & `e52e28a45` — Portal/GO Use & Cure Validation:** Switched to `GetDistance3dToCenter(go)` and `gameObject->Use(bot)` in `ai/playerbot/strategy/actions/UseItemAction.cpp`; added `CurePartyMemberAction::GetTarget()`/`Execute()` validation & reset (`ai/playerbot/strategy/actions/GenericSpellActions.h/.cpp`) and `checkInterval = 1` on `PartyMemberNeedCureTrigger` (`ai/playerbot/strategy/triggers/CureTriggers.h`).
- **Engine & Context Zero-Alloc Hot Path:**
  - `Action.h` (`const std::string& getName()`), `Engine.h` / `Engine.cpp` (cached `defaultActionsCache`, zero-alloc `PushAgain` & `MultiplyAndPush(std::vector<NextAction> const&)`, cached `force rebuff` value pointers, dead `actionName` removal, `LogAction` early-out before `vsnprintf`).
  - `AiObjectContext.h` & `NamedObjectContext.h` (`std::to_chars` replacing `std::ostringstream`, `std::unordered_map` for `created`, `std::vector` + flat `lookupCache` for `NamedObjectContextList`).
  - `ValueMacros.h` (`AI_VALUE_REF`/`AI_VALUE2_REF`/`PAI_VALUE_REF`/`PAI_VALUE2_REF`) migrated in `AttackerCountValues.cpp`, `PlayerbotAI.cpp`, `MovementActions.cpp`, `MaintenanceValues.h`, and `ItemCountValue.cpp`.
  - `PlayerbotAIPackets.cpp` (lock-free `handlers.find(opcode)` before `m_botPacketMutex`), `TravelValues.cpp` (`static const` `gatheringSkills`), and `TravelValues.h`/`MaintenanceValues.h`/`NearestUnitsValue.h` interval tuning.
