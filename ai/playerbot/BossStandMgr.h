#pragma once

#include "BossStandPolicy.h"
#include "DungeonPlanReloadPolicy.h"

#include <cstdint>

namespace ai
{
    // The stand sets (BossStandPolicy.h), loaded by LoadBossStands() and hot-reloaded by `.bot run reloadplans`.
    ReloadableTable<BossStandTable>& BossStandHolder();
    BossStandTable& GetBossStands();

    // Reads `ai_boss_stand` once at startup (one pass over the rows) and seals the table. A second call does nothing.
    void LoadBossStands();

    // One pass over `ai_boss_stand` into an empty table, then its seal: returns the rows skipped.
    std::uint32_t ReadBossStandRows(BossStandTable& table, std::uint64_t* rowsRead = nullptr);
}
