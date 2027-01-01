#pragma once

// Pure quest-site anti-crowding and level-scaled gold reserve helpers.
// Independent clean-room implementation (zero donor code copied, zero core deps).
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <cstdint>

namespace TortoiseBots
{

// Returns true when a bot should yield a crowded quest camp to real players /
// earlier-arriving bots instead of stripping every spawn.
inline bool ShouldYieldQuestSite(uint32_t humanPlayersAtSite,
                                 uint32_t botsAtSite,
                                 uint32_t maxBotsWithHumans = 1U,
                                 uint32_t maxBotsSolo = 3U) noexcept
{
    if (humanPlayersAtSite > 0)
        return botsAtSite >= maxBotsWithHumans;
    return botsAtSite >= maxBotsSolo;
}

// Minimum copper reserve a bot should keep before optional AH/vendor spending,
// scaled gently with character level (Vanilla economy ranges).
inline uint32_t GoldReserveCopperForLevel(uint32_t level) noexcept
{
    if (level < 10)
        return 500U;      // 5s
    if (level < 20)
        return 5000U;     // 50s
    if (level < 40)
        return 50000U;    // 5g
    if (level < 60)
        return 250000U;   // 25g
    return 1000000U;      // 100g
}

// Overflow-safe reserve addition clamped to UINT32_MAX.
inline uint32_t AddReserveSaturated(uint32_t baseCopper, uint32_t extraCopper) noexcept
{
    constexpr uint32_t kMax = 0xFFFFFFFFU;
    return (baseCopper > kMax - extraCopper) ? kMax : (baseCopper + extraCopper);
}

} // namespace TortoiseBots
