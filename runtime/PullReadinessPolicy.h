#pragma once

// Pure pre-pull mana hold, structured pull rejection reasons, unreachable-pack
// TTL cache, and leader-relative loot leash guards for autonomous party/dungeon
// play. Independent clean-room implementation (zero donor code copied, zero core deps).
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace TortoiseBots
{

enum class PullRejectReason : uint8_t
{
    None = 0,
    TargetInvalid,
    OutOfRange,
    Moving,
    WaitingForSoakers,
    HealerManaLow,
    TankHolding,
    PackBlocked
};

inline char const* PullRejectReasonName(PullRejectReason reason) noexcept
{
    switch (reason)
    {
        case PullRejectReason::None:              return "none";
        case PullRejectReason::TargetInvalid:     return "target_invalid";
        case PullRejectReason::OutOfRange:        return "out_of_range";
        case PullRejectReason::Moving:            return "moving";
        case PullRejectReason::WaitingForSoakers: return "waiting_for_soakers";
        case PullRejectReason::HealerManaLow:     return "healer_mana_low";
        case PullRejectReason::TankHolding:       return "tank_holding";
        case PullRejectReason::PackBlocked:       return "pack_blocked";
    }
    return "unknown";
}

// Returns true when casters should hold pre-pull CC/openers because the tank
// is waiting or healer mana is below the configured readiness floor.
inline bool LeadManaWaitHolding(float healerManaPct, float minManaPct, bool tankHolding) noexcept
{
    if (tankHolding)
        return true;
    return healerManaPct < minManaPct;
}

// Leader-relative loot leash with idle-mob safety clearance (yards).
inline bool LootLeashAllows(float distToLeaderYd, float nearestIdleMobYd, bool isHumanLeader) noexcept
{
    float const maxLeashYd = isHumanLeader ? 25.0f : 18.0f;
    float const minMobClearYd = 16.0f;
    return distToLeaderYd <= maxLeashYd && nearestIdleMobYd >= minMobClearYd;
}

// Bounded TTL cache of temporarily unreachable dungeon/world packs so a tank
// does not loop endlessly trying to pull a pack across broken terrain.
class PackPullGate
{
public:
    static constexpr std::size_t kMaxEntries = 256;
    static constexpr uint64_t kDefaultTtlMs = 120000ULL;

    void RecordFailure(uint64_t packKey, uint64_t nowMs, uint64_t ttlMs = kDefaultTtlMs)
    {
        auto it = m_blocked.find(packKey);
        if (it == m_blocked.end() && m_blocked.size() >= kMaxEntries)
        {
            auto oldest = m_blocked.begin();
            for (auto scan = m_blocked.begin(); scan != m_blocked.end(); ++scan)
            {
                if (scan->second < oldest->second)
                    oldest = scan;
            }
            m_blocked.erase(oldest);
        }
        m_blocked[packKey] = nowMs + ttlMs;
    }

    bool IsBlocked(uint64_t packKey, uint64_t nowMs) const noexcept
    {
        auto it = m_blocked.find(packKey);
        return it != m_blocked.end() && it->second > nowMs;
    }

    void ClearOnSuccess(uint64_t packKey) noexcept
    {
        m_blocked.erase(packKey);
    }

    std::size_t Prune(uint64_t nowMs)
    {
        std::size_t removed = 0;
        for (auto it = m_blocked.begin(); it != m_blocked.end();)
        {
            if (it->second <= nowMs)
            {
                it = m_blocked.erase(it);
                ++removed;
            }
            else
            {
                ++it;
            }
        }
        return removed;
    }

    std::size_t Size() const noexcept { return m_blocked.size(); }
    void Clear() noexcept { m_blocked.clear(); }

private:
    std::unordered_map<uint64_t, uint64_t> m_blocked;
};

} // namespace TortoiseBots
