#pragma once

// Pure raid geometry, tank-heal slot quotas, and sticky heal-group helpers.
// Independent clean-room implementation (zero donor code copied, zero core deps).
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <cmath>
#include <cstdint>

namespace TortoiseBots
{

struct Vec2
{
    float x = 0.0f;
    float y = 0.0f;
};

// Computes a spot `distYd` behind a boss facing `bossFacingRad` (with optional arc spread offset).
inline Vec2 RearArcSpot(Vec2 bossPos, float bossFacingRad, float distYd, float arcOffsetRad = 0.0f) noexcept
{
    float const angle = bossFacingRad + 3.14159265f + arcOffsetRad;
    return {bossPos.x + std::cos(angle) * distYd, bossPos.y + std::sin(angle) * distYd};
}

// Computes a tanking spot `distYd` in front of the boss facing away from the raid.
inline Vec2 FaceAwaySpot(Vec2 bossPos, float raidCenterAngleRad, float distYd) noexcept
{
    float const angle = raidCenterAngleRad + 3.14159265f;
    return {bossPos.x + std::cos(angle) * distYd, bossPos.y + std::sin(angle) * distYd};
}

// Returns true when `point` lies inside the boss's front cleave cone (`halfConeRad`).
inline bool IsInFrontSector(Vec2 bossPos, float bossFacingRad, Vec2 point, float halfConeRad = 0.785398f) noexcept
{
    float const dx = point.x - bossPos.x;
    float const dy = point.y - bossPos.y;
    if (dx == 0.0f && dy == 0.0f)
        return false;
    float const ang = std::atan2(dy, dx);
    float diff = ang - bossFacingRad;
    while (diff > 3.14159265f)
        diff -= 6.28318530f;
    while (diff < -3.14159265f)
        diff += 6.28318530f;
    return std::fabs(diff) <= halfConeRad;
}

// Deterministic minimum tank-healer quota based on total healer count.
inline uint32_t TankHealSlotQuota(uint32_t totalHealers, bool isMainTank) noexcept
{
    if (totalHealers == 0)
        return 0;
    if (isMainTank)
        return totalHealers >= 4 ? 2U : 1U;
    return totalHealers >= 6 ? 1U : 0U;
}

// Assigns a healer index deterministically to a raid subgroup to prevent triage pile-ups.
inline uint32_t StickyHealGroup(uint32_t healerIndex, uint32_t activeSubgroups) noexcept
{
    return activeSubgroups > 0 ? (healerIndex % activeSubgroups) : 0U;
}

} // namespace TortoiseBots
