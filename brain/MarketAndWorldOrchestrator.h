#pragma once

#include "BrainTypes.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace TortoiseBots
{
namespace Brain
{

struct AuctionTelemetry
{
    uint64_t playerSales = 0;
    uint64_t playerExpired = 0;
    uint64_t ahBotIgnored = 0;
    uint64_t totalCopperCleared = 0;
    size_t trackedItems = 0;
};

struct GroupQuota
{
    uint8_t targetSize = 5;
    uint8_t tanks = 1;
    uint8_t healers = 1;
    uint8_t dps = 3;
};

struct ReaperCandidate
{
    uint64_t botGuid = 0;
    uint32_t mapId = 0;
    uint32_t instanceId = 0;
    bool isDead = false;
    bool inCombat = false;
    bool inManagedRun = false;
};

// Pure C++17 living-world orchestrator covering ai-mmo Living World v3 and
// patches 0018/0020/0021/0022/0023/0026:
//   - Player-driven EWMA auction house scarcity/glut pricing & errand gating
//   - Global battleground active-bot cap / slot reservations (0018)
//   - Dungeon/raid quota scaling & idle recruitment eligibility (0020/0022)
//   - Orphan dungeon bot reaper state tracking (0023)
//
// All public methods are thread-safe.
class MarketAndWorldOrchestrator
{
public:
    static constexpr double kEwmaAlpha = 0.25;
    static constexpr double kMeanReversionFactor = 0.7;
    static constexpr int32_t kMinPricingBiasPct = -28;
    static constexpr int32_t kMaxPricingBiasPct = 28;
    static constexpr uint8_t kMinRaidRecruitmentLevel = 55;

    MarketAndWorldOrchestrator() = default;

    void Configure(const LlmBrainConfig& cfg);

    // EWMA Auction House Scarcity/Glut Pricing Model
    void RecordAuctionOutcome(const AuctionOutcomeEvent& ev);
    int32_t ComputePricingBiasPct(uint32_t itemEntry) const;
    void DecayMarketSignals();
    bool ShouldRunAhErrand(const SoulSnapshot& snap, float distToAuctioneerYards) const;
    AuctionTelemetry GetAuctionTelemetry() const;

    // Global BG Active-Bot Cap & Premade Throttle (0018)
    bool TryReserveBgSlot(uint64_t botGuid, uint64_t nowMs);
    void ReleaseBgSlot(uint64_t botGuid);
    void ResetBgSlots();
    size_t ActiveBgBotCount() const;

    // Dungeon/Raid Quota Scaling & Idle Party Eligibility (0020/0022)
    static GroupQuota ComputeGroupQuota(bool isRaid, uint32_t configuredMaxRaidSize = 20);
    static bool IsEligibleForRaidRecruitment(const SoulSnapshot& snap);

    // Orphan Dungeon Bot Reaper State Tracker (0023)
    void TrackDungeonOccupant(const ReaperCandidate& c, uint64_t nowMs);
    void RemoveDungeonOccupant(uint64_t botGuid);
    std::vector<uint64_t> CollectOrphansToEvacuate(uint64_t nowMs);

private:
    struct TrackedOccupant
    {
        ReaperCandidate candidate;
        bool isOrphan = false;
        uint64_t orphanSinceMs = 0;
        uint64_t lastSeenMs = 0;
    };

    mutable std::mutex m_mutex;
    LlmBrainConfig m_config;

    // Item entry -> normalized EWMA scarcity/glut signal in [-1.0, +1.0]
    std::unordered_map<uint32_t, double> m_itemSignals;
    AuctionTelemetry m_telemetry;

    // Bot GUID -> reservation timestamp (ms)
    std::unordered_map<uint64_t, uint64_t> m_bgSlots;

    // Bot GUID -> tracked dungeon occupant state
    std::unordered_map<uint64_t, TrackedOccupant> m_dungeonOccupants;
    bool m_hasSweptReaper = false;
    uint64_t m_lastReaperSweepMs = 0;
};

} // namespace Brain
} // namespace TortoiseBots
