#pragma once

// Pure population shaping and resource-budget guards for TortoiseBots.
// Independent clean-room implementation of area crowd caps, time-of-day
// population rhythm, process RSS spawn gating, and faction-balanced login
// budget splitting. Zero core dependencies.
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <algorithm>
#include <cstdint>

namespace TortoiseBots
{

// Returns how many additional bots may enter an area before hitting cap.
// cap == 0 disables the area cap and returns UINT32_MAX.
inline uint32_t AreaCapRoomFor(uint32_t currentInArea, uint32_t maxInArea) noexcept
{
    if (maxInArea == 0)
        return 0xFFFFFFFFU;
    return currentInArea < maxInArea ? (maxInArea - currentInArea) : 0U;
}

// Returns how many bots exceed the configured area cap (0 if within cap or disabled).
inline uint32_t AreaCapExcessBots(uint32_t currentInArea, uint32_t maxInArea) noexcept
{
    if (maxInArea == 0 || currentInArea <= maxInArea)
        return 0U;
    return currentInArea - maxInArea;
}

// Optional smooth time-of-day multiplier in percent (60..125).
// Off-peak early morning lowers target to ~60%; evening prime time peaks at ~125%.
inline uint32_t DayRhythmPercent(uint32_t utcHour) noexcept
{
    static constexpr uint32_t kCurve[24] = {
        95, 85, 75, 65, 60, 60, 65, 75,
        85, 90, 95, 100, 100, 100, 105, 110,
        115, 120, 125, 125, 120, 115, 110, 100
    };
    return kCurve[utcHour % 24U];
}

// Applies DayRhythmPercent to a base target population while respecting [minBots, maxBots].
inline uint32_t DayRhythmTarget(uint32_t baseTarget, uint32_t utcHour, uint32_t minBots, uint32_t maxBots) noexcept
{
    uint32_t const scaled = (baseTarget * DayRhythmPercent(utcHour)) / 100U;
    if (maxBots > 0 && maxBots < minBots)
        return maxBots;
    uint32_t out = scaled < minBots ? minBots : scaled;
    if (maxBots > 0 && out > maxBots)
        out = maxBots;
    return out;
}

// Soft/hard RSS spawn gate. budgetMb == 0 disables the check (always allows).
// Regular background fills stop at 100% budget; player proximity bubble spawns
// are permitted up to 115% before hard-stopping.
inline bool RssBudgetAllowsSpawn(uint64_t currentRssMb, uint64_t budgetMb, bool isProximityBubble) noexcept
{
    if (budgetMb == 0)
        return true;
    uint64_t const limitMb = isProximityBubble ? (budgetMb * 115ULL) / 100ULL : budgetMb;
    return currentRssMb < limitMb;
}

struct FactionLoginShare
{
    uint32_t alliance = 0;
    uint32_t horde = 0;
};

// Splits a per-interval login budget across Alliance and Horde so neither
// faction can starve the other during pool ramp-up.
inline FactionLoginShare SplitFactionLoginBudget(uint32_t totalPerInterval,
                                                 uint32_t allianceOnline,
                                                 uint32_t hordeOnline) noexcept
{
    FactionLoginShare out{};
    if (totalPerInterval == 0)
        return out;
    if (totalPerInterval == 1)
    {
        if (allianceOnline <= hordeOnline)
            out.alliance = 1;
        else
            out.horde = 1;
        return out;
    }
    uint32_t const half = totalPerInterval / 2U;
    uint32_t const rem = totalPerInterval % 2U;
    out.alliance = half;
    out.horde = half;
    if (rem > 0)
    {
        if (allianceOnline <= hordeOnline)
            ++out.alliance;
        else
            ++out.horde;
    }
    return out;
}

} // namespace TortoiseBots
