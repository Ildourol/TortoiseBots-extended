#pragma once

// Pure battleground objective & assault-wave coordination helpers.
// Independent clean-room implementation (zero donor code copied, zero core deps).
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <cstdint>

namespace TortoiseBots
{

// Returns true when an incoming bot cannot reach a contested node before it flips.
inline bool CanArriveBeforeFlip(float distYd, float speedYdPerSec, float timeToFlipSec) noexcept
{
    if (speedYdPerSec <= 0.1f || timeToFlipSec <= 0.0f)
        return false;
    return (distYd / speedYdPerSec) + 1.0f < timeToFlipSec;
}

// Returns true when a bot should abort capturing a node because it is outnumbered or out of range.
inline bool ShouldAbortCapture(uint32_t nearbyEnemies, uint32_t nearbyAllies, bool lowHp) noexcept
{
    if (lowHp && nearbyEnemies > 0)
        return true;
    return nearbyEnemies >= nearbyAllies + 2U;
}

// Returns true when an assault wave has enough grouped players to push together.
inline bool WaveReinforceReady(uint32_t groupedCount, uint32_t minWaveSize, uint64_t waitedMs, uint64_t maxWaitMs = 20000ULL) noexcept
{
    if (groupedCount == 0)
        return false;
    return groupedCount >= minWaveSize || waitedMs >= maxWaitMs;
}

// Conservative enemy-graveyard camping guard: only hold near GY when ahead and defending a lead.
inline bool ShouldCampEnemyGraveyard(bool teamHoldsLead, uint32_t alliesNearGy, bool isFlagMap) noexcept
{
    if (isFlagMap)
        return false;
    return teamHoldsLead && alliesNearGy >= 3U;
}

} // namespace TortoiseBots
