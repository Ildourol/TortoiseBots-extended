// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>

// Adapted from Karrz1/Karrz-playerbots-wow-forever (commit 65d6312ea09405863a5bca2a55a3d66be5e87302)
// src/modules/PlayerbotV2/Api/PartialRouteStall.h (GPL-2.0-or-later, Copyright Karrz).
//
// Distinguishes a winding short-range partial route (where Detour's partial end
// temporarily lies farther from the goal than the start) from a genuinely
// stalled off-mesh destination.

namespace TortoiseBots
{

// Returns true when a partial path appears truncated by Detour's polygon limit
// rather than stuck against an off-mesh obstacle.
inline bool PartialIsTruncatedRoute(float startDistToGoalYd,
                                    float partialEndDistToGoalYd,
                                    float partialLengthYd) noexcept
{
    if (partialLengthYd < 10.0f)
        return false;
    // Long route that actually made meaningful progress (>= 50% of start distance)
    // or a winding short route (< 100 yd) whose partial leg covers enough ground.
    if (partialEndDistToGoalYd < startDistToGoalYd * 0.85f)
        return true;
    return startDistToGoalYd < 100.0f && partialLengthYd >= 20.0f;
}

// Allows continuing a partial route while retries remain and either it is a
// truncated route or the bot has not yet hit the stall cap.
inline bool AllowPartialRoute(bool truncatedRoute, uint32_t consecutiveNoProgress, uint32_t maxStalls = 3) noexcept
{
    if (truncatedRoute && consecutiveNoProgress < maxStalls + 2)
        return true;
    return consecutiveNoProgress < maxStalls;
}

} // namespace TortoiseBots
