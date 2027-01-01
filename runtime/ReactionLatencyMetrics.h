#pragma once

// Lightweight world-thread reaction latency histogram for TortoiseBots.
// Independent clean-room implementation inspired by behavioral reaction metrics
// (no donor code copied). Tracks GCD gap, interrupt reaction gap, and hazard
// move gap across 6 fixed millisecond buckets with zero heap allocations.
//
// License: AGPL-3.0-or-later OR GPL-2.0-or-later (see NOTICE.md).

#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace TortoiseBots
{

struct LatencyHistogram
{
    static constexpr std::size_t kBucketCount = 6;
    // Upper bounds (ms): <100, <250, <500, <1000, <2000, >=2000.
    std::array<uint32_t, kBucketCount> buckets{};
    uint64_t count = 0;
    uint64_t sumMs = 0;
    uint32_t maxMs = 0;

    void Record(uint32_t gapMs) noexcept
    {
        ++count;
        sumMs += gapMs;
        if (gapMs > maxMs)
            maxMs = gapMs;
        if (gapMs < 100)
            ++buckets[0];
        else if (gapMs < 250)
            ++buckets[1];
        else if (gapMs < 500)
            ++buckets[2];
        else if (gapMs < 1000)
            ++buckets[3];
        else if (gapMs < 2000)
            ++buckets[4];
        else
            ++buckets[5];
    }

    uint32_t AvgMs() const noexcept
    {
        return count > 0 ? static_cast<uint32_t>(sumMs / count) : 0U;
    }

    void Reset() noexcept
    {
        buckets.fill(0);
        count = 0;
        sumMs = 0;
        maxMs = 0;
    }
};

class ReactionLatencyMetrics
{
public:
    static constexpr uint64_t kDefaultFlushIntervalMs = 60000ULL;

    void RecordGcdGap(uint32_t gapMs) noexcept { m_gcd.Record(gapMs); }
    void RecordInterruptGap(uint32_t gapMs) noexcept { m_interrupt.Record(gapMs); }
    void RecordHazardMoveGap(uint32_t gapMs) noexcept { m_hazard.Record(gapMs); }

    LatencyHistogram const& Gcd() const noexcept { return m_gcd; }
    LatencyHistogram const& Interrupt() const noexcept { return m_interrupt; }
    LatencyHistogram const& Hazard() const noexcept { return m_hazard; }

    bool ShouldFlush(uint64_t nowMs, uint64_t intervalMs = kDefaultFlushIntervalMs) const noexcept
    {
        return (m_gcd.count + m_interrupt.count + m_hazard.count) > 0 &&
            (m_lastFlushMs == 0 || (nowMs >= m_lastFlushMs && nowMs - m_lastFlushMs >= intervalMs));
    }

    std::string FormatSummaryAndReset(uint64_t nowMs)
    {
        char buf[256];
        std::snprintf(buf, sizeof(buf),
            "reaction_ms gcd(n=%llu,avg=%u,max=%u) kick(n=%llu,avg=%u,max=%u) hazard(n=%llu,avg=%u,max=%u)",
            static_cast<unsigned long long>(m_gcd.count), m_gcd.AvgMs(), m_gcd.maxMs,
            static_cast<unsigned long long>(m_interrupt.count), m_interrupt.AvgMs(), m_interrupt.maxMs,
            static_cast<unsigned long long>(m_hazard.count), m_hazard.AvgMs(), m_hazard.maxMs);
        m_gcd.Reset();
        m_interrupt.Reset();
        m_hazard.Reset();
        m_lastFlushMs = nowMs;
        return std::string(buf);
    }

    void Reset() noexcept
    {
        m_gcd.Reset();
        m_interrupt.Reset();
        m_hazard.Reset();
        m_lastFlushMs = 0;
    }

private:
    LatencyHistogram m_gcd{};
    LatencyHistogram m_interrupt{};
    LatencyHistogram m_hazard{};
    uint64_t m_lastFlushMs = 0;
};

} // namespace TortoiseBots
