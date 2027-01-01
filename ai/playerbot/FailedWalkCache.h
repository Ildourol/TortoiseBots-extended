#pragma once

// Bounded, TTL-expiring (map, from_cell_50y, to_cell_25y) failed-walk cache.
// Independent clean-room implementation to avoid repeated expensive Detour
// NOPATH probes when multiple bots encounter the same broken terrain seam.
// Requires >= 2 failures before blocking; clears immediately on success.
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace TortoiseBots
{

struct FailedWalkKey
{
    uint32_t mapId = 0;
    int32_t fromX = 0;
    int32_t fromY = 0;
    int32_t toX = 0;
    int32_t toY = 0;

    bool operator==(FailedWalkKey const& o) const noexcept
    {
        return mapId == o.mapId && fromX == o.fromX && fromY == o.fromY &&
            toX == o.toX && toY == o.toY;
    }
};

struct FailedWalkKeyHash
{
    std::size_t operator()(FailedWalkKey const& k) const noexcept
    {
        uint64_t h = static_cast<uint64_t>(k.mapId) * 0x9E3779B97F4A7C15ULL;
        h ^= static_cast<uint64_t>(static_cast<uint32_t>(k.fromX)) * 0xBF58476D1CE4E5B9ULL;
        h ^= static_cast<uint64_t>(static_cast<uint32_t>(k.fromY)) * 0x94D049BB133111EBULL;
        h ^= static_cast<uint64_t>(static_cast<uint32_t>(k.toX)) * 0xD6E8FEB86659FD93ULL;
        h ^= static_cast<uint64_t>(static_cast<uint32_t>(k.toY)) * 0xA0761D6478BD642FULL;
        return static_cast<std::size_t>(h ^ (h >> 32));
    }
};

inline FailedWalkKey MakeFailedWalkKey(uint32_t mapId,
                                       float fromX, float fromY,
                                       float toX, float toY) noexcept
{
    FailedWalkKey k{};
    k.mapId = mapId;
    k.fromX = static_cast<int32_t>(std::floor(fromX / 50.0f));
    k.fromY = static_cast<int32_t>(std::floor(fromY / 50.0f));
    k.toX = static_cast<int32_t>(std::floor(toX / 25.0f));
    k.toY = static_cast<int32_t>(std::floor(toY / 25.0f));
    return k;
}

class FailedWalkCache
{
public:
    static constexpr std::size_t kMaxEntries = 4096;
    static constexpr uint32_t kBlockThreshold = 2;
    static constexpr uint64_t kDefaultTtlMs = 600000ULL; // 10 minutes

    void RecordFailure(FailedWalkKey const& key, uint64_t nowMs, uint64_t ttlMs = kDefaultTtlMs)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_entries.find(key);
        if (it == m_entries.end())
        {
            if (m_entries.size() >= kMaxEntries)
            {
                auto victim = m_entries.begin();
                for (auto scan = m_entries.begin(); scan != m_entries.end(); ++scan)
                {
                    if (scan->second.expiresMs < victim->second.expiresMs)
                        victim = scan;
                }
                m_entries.erase(victim);
            }
            m_entries.emplace(key, Entry{1, nowMs + ttlMs});
            return;
        }
        if (it->second.expiresMs <= nowMs)
            it->second.failures = 1;
        else if (it->second.failures < 255)
            ++it->second.failures;
        it->second.expiresMs = nowMs + ttlMs;
    }

    bool IsBlocked(FailedWalkKey const& key, uint64_t nowMs) const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_entries.find(key);
        return it != m_entries.end() && it->second.expiresMs > nowMs &&
            it->second.failures >= kBlockThreshold;
    }

    void ClearOnSuccess(FailedWalkKey const& key)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_entries.erase(key);
    }

    std::size_t Size() const
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_entries.size();
    }

    void Clear()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_entries.clear();
    }

private:
    struct Entry
    {
        uint32_t failures = 0;
        uint64_t expiresMs = 0;
    };

    mutable std::mutex m_mutex;
    std::unordered_map<FailedWalkKey, Entry, FailedWalkKeyHash> m_entries;
};

} // namespace TortoiseBots
