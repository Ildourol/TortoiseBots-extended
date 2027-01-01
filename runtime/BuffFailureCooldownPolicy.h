#pragma once

// Complementary supporting policy (inspired by windrunner-wow 429daf7, clean-room).
// Tracks failed buff attempts per (spellId, targetGuid) over a sliding window
// so a buff that keeps failing (GM invisibility, phasing, immunity) is placed
// on a short cooldown instead of looping forever while starving the rest of the
// party. Bounded capacity keeps memory flat even at 1,000 active bots.
//
// Gated behind AiPlayerbot.BuffFailureCooldown (default 1 / ON).

#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace TortoiseBots {
namespace BuffFailureCooldown {

constexpr std::uint32_t kMaxFailures = 3;
constexpr std::uint32_t kWindowMs = 60000;
constexpr std::uint32_t kCooldownMs = 180000;
constexpr std::size_t kMaxEntries = 2048;

struct Key
{
    std::uint32_t spellId = 0;
    std::uint64_t targetGuid = 0;

    bool operator==(Key const& other) const
    {
        return spellId == other.spellId && targetGuid == other.targetGuid;
    }
};

struct KeyHash
{
    std::size_t operator()(Key const& k) const
    {
        std::size_t h1 = std::hash<std::uint32_t>{}(k.spellId);
        std::size_t h2 = std::hash<std::uint64_t>{}(k.targetGuid);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

struct Entry
{
    std::uint32_t firstFailMs = 0;
    std::uint32_t cooldownUntilMs = 0;
    std::uint32_t count = 0;
};

class Tracker
{
public:
    bool IsOnCooldown(std::uint32_t spellId, std::uint64_t targetGuid, std::uint32_t nowMs) const
    {
        auto it = m_entries.find(Key{ spellId, targetGuid });
        if (it == m_entries.end() || it->second.cooldownUntilMs == 0)
            return false;
        return static_cast<std::int32_t>(it->second.cooldownUntilMs - nowMs) > 0;
    }

    void RecordSuccess(std::uint32_t spellId, std::uint64_t targetGuid)
    {
        m_entries.erase(Key{ spellId, targetGuid });
    }

    void RecordFailure(std::uint32_t spellId, std::uint64_t targetGuid, std::uint32_t nowMs)
    {
        if (m_entries.size() >= kMaxEntries)
            PruneExpired(nowMs);
        if (m_entries.size() >= kMaxEntries)
            m_entries.clear();

        Entry& e = m_entries[Key{ spellId, targetGuid }];
        if (e.count == 0 || static_cast<std::uint32_t>(nowMs - e.firstFailMs) > kWindowMs)
        {
            e.firstFailMs = nowMs;
            e.count = 1;
            e.cooldownUntilMs = 0;
            return;
        }

        if (++e.count >= kMaxFailures)
            e.cooldownUntilMs = nowMs + kCooldownMs;
    }

    void PruneExpired(std::uint32_t nowMs)
    {
        for (auto it = m_entries.begin(); it != m_entries.end(); )
        {
            bool expiredCooldown = it->second.cooldownUntilMs > 0 &&
                static_cast<std::int32_t>(it->second.cooldownUntilMs - nowMs) <= 0;
            bool expiredWindow = it->second.cooldownUntilMs == 0 &&
                static_cast<std::uint32_t>(nowMs - it->second.firstFailMs) > kWindowMs;
            if (expiredCooldown || expiredWindow)
                it = m_entries.erase(it);
            else
                ++it;
        }
    }

private:
    std::unordered_map<Key, Entry, KeyHash> m_entries;
};

} // namespace BuffFailureCooldown
} // namespace TortoiseBots
