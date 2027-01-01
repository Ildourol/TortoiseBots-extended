// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>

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
    // Long route that actually made meaningful progress (>= 15% closer)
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

// Bounded per-(actor, quantized-destination) tracker so AllowPartialRoute()'s
// stall cap is actually reachable across repeated partial-path failures.
class PartialRouteStallTracker
{
public:
    static constexpr std::size_t kMaxEntries = 1024;
    static constexpr uint32_t kExpiryMs = 30000;

    static uint64_t MakeKey(uint64_t actorGuid, float x, float y, float z) noexcept
    {
        auto q = [](float v) -> uint64_t {
            int64_t qi = static_cast<int64_t>(v * 0.5f); // 2-yard buckets
            return static_cast<uint64_t>(qi) & 0xFFFFULL;
        };
        uint64_t destHash = (q(x) << 32) ^ (q(y) << 16) ^ q(z);
        return actorGuid ^ (destHash * 0x9e3779b97f4a7c15ULL);
    }

    uint32_t RecordPartial(uint64_t key, bool madeProgress, uint32_t nowMs)
    {
        if (madeProgress)
        {
            m_entries.erase(key);
            return 0;
        }
        if (m_entries.size() >= kMaxEntries)
            Prune(nowMs);
        if (m_entries.size() >= kMaxEntries)
            m_entries.clear();

        Entry& e = m_entries[key];
        if (e.lastMs != 0 && static_cast<uint32_t>(nowMs - e.lastMs) > kExpiryMs)
            e.count = 0;
        e.lastMs = nowMs;
        return ++e.count;
    }

    void Clear(uint64_t key) noexcept { m_entries.erase(key); }

    void Prune(uint32_t nowMs)
    {
        for (auto it = m_entries.begin(); it != m_entries.end();)
        {
            if (static_cast<uint32_t>(nowMs - it->second.lastMs) > kExpiryMs)
                it = m_entries.erase(it);
            else
                ++it;
        }
    }

    std::size_t Size() const noexcept { return m_entries.size(); }

private:
    struct Entry
    {
        uint32_t count = 0;
        uint32_t lastMs = 0;
    };

    std::unordered_map<uint64_t, Entry> m_entries;
};

} // namespace TortoiseBots
