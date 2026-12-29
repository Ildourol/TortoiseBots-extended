#include "MarketAndWorldOrchestrator.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace TortoiseBots
{
namespace Brain
{
namespace
{

constexpr double kSignalPruneEpsilon = 1e-4;

int32_t SignalToBiasPct(double signal)
{
    const double clamped = std::clamp(signal, -1.0, 1.0);
    const long rounded = std::lround(clamped * static_cast<double>(MarketAndWorldOrchestrator::kMaxPricingBiasPct));
    return std::clamp(
        static_cast<int32_t>(rounded),
        MarketAndWorldOrchestrator::kMinPricingBiasPct,
        MarketAndWorldOrchestrator::kMaxPricingBiasPct);
}

uint64_t SaturatingAdd(uint64_t a, uint64_t b)
{
    const uint64_t maxVal = std::numeric_limits<uint64_t>::max();
    return (b > maxVal - a) ? maxVal : (a + b);
}

uint64_t SaturatingMul(uint64_t a, uint64_t b)
{
    if (a == 0 || b == 0)
        return 0;
    const uint64_t maxVal = std::numeric_limits<uint64_t>::max();
    return (a > maxVal / b) ? maxVal : (a * b);
}

} // namespace

void MarketAndWorldOrchestrator::Configure(const LlmBrainConfig& cfg)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_config = cfg;
}

void MarketAndWorldOrchestrator::RecordAuctionOutcome(const AuctionOutcomeEvent& ev)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Explicitly ignore AHBot listings/sales so player-driven telemetry and EWMA
    // pricing are never polluted by synthetic market churn.
    if (ev.sellerIsAhBot)
    {
        ++m_telemetry.ahBotIgnored;
        return;
    }

    if (ev.sold)
    {
        ++m_telemetry.playerSales;
        const uint64_t count = static_cast<uint64_t>((std::max)(static_cast<uint32_t>(1u), ev.stackCount));
        const uint64_t saleCopper = SaturatingMul(ev.unitPriceCopper, count);
        m_telemetry.totalCopperCleared = SaturatingAdd(m_telemetry.totalCopperCleared, saleCopper);
    }
    else
    {
        ++m_telemetry.playerExpired;
    }

    if (ev.itemEntry == 0)
        return;

    const double observation = ev.sold ? 1.0 : -1.0;
    double& signal = m_itemSignals[ev.itemEntry];
    signal = std::clamp(
        (1.0 - kEwmaAlpha) * signal + kEwmaAlpha * observation,
        -1.0,
        1.0);
}

int32_t MarketAndWorldOrchestrator::ComputePricingBiasPct(uint32_t itemEntry) const
{
    if (itemEntry == 0)
        return 0;

    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_itemSignals.find(itemEntry);
    if (it == m_itemSignals.end())
        return 0;

    return SignalToBiasPct(it->second);
}

void MarketAndWorldOrchestrator::DecayMarketSignals()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (auto it = m_itemSignals.begin(); it != m_itemSignals.end();)
    {
        it->second *= kMeanReversionFactor;
        if (std::abs(it->second) < kSignalPruneEpsilon)
            it = m_itemSignals.erase(it);
        else
            ++it;
    }
}

bool MarketAndWorldOrchestrator::ShouldRunAhErrand(const SoulSnapshot& snap, float distToAuctioneerYards) const
{
    if (snap.isDead || snap.inCombat || snap.inDungeon || snap.inRaid || snap.inBattleground || snap.instanceId != 0)
        return false;

    if (!snap.hasSurplusTradeGoods)
        return false;

    std::lock_guard<std::mutex> lock(m_mutex);
    if (snap.nearAuctioneer)
        return true;

    return std::isfinite(distToAuctioneerYards)
        && distToAuctioneerYards >= 0.0f
        && distToAuctioneerYards <= m_config.ahErrandMaxDistYards;
}

AuctionTelemetry MarketAndWorldOrchestrator::GetAuctionTelemetry() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    AuctionTelemetry out = m_telemetry;
    out.trackedItems = m_itemSignals.size();
    return out;
}

bool MarketAndWorldOrchestrator::TryReserveBgSlot(uint64_t botGuid, uint64_t nowMs)
{
    if (botGuid == 0)
        return false;

    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_bgSlots.find(botGuid);
    if (it != m_bgSlots.end())
    {
        it->second = nowMs;
        return true;
    }

    if (m_bgSlots.size() >= static_cast<size_t>(m_config.maxActiveBgBots))
        return false;

    m_bgSlots.emplace(botGuid, nowMs);
    return true;
}

void MarketAndWorldOrchestrator::ReleaseBgSlot(uint64_t botGuid)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_bgSlots.erase(botGuid);
}

void MarketAndWorldOrchestrator::ResetBgSlots()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_bgSlots.clear();
}

size_t MarketAndWorldOrchestrator::ActiveBgBotCount() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bgSlots.size();
}

GroupQuota MarketAndWorldOrchestrator::ComputeGroupQuota(bool isRaid, uint32_t configuredMaxRaidSize)
{
    if (!isRaid)
        return GroupQuota{ 5, 1, 1, 3 };

    const uint32_t clampedSize = std::clamp<uint32_t>(configuredMaxRaidSize, 10u, 40u);
    const uint32_t tanks = (clampedSize >= 35u) ? 4u : ((clampedSize >= 28u) ? 3u : 2u);
    const uint32_t healers = (std::max)(static_cast<uint32_t>(2u), clampedSize / 5u);
    const uint32_t dps = (clampedSize > tanks + healers) ? (clampedSize - tanks - healers) : 0u;

    return GroupQuota{
        static_cast<uint8_t>(clampedSize),
        static_cast<uint8_t>(tanks),
        static_cast<uint8_t>(healers),
        static_cast<uint8_t>(dps)
    };
}

bool MarketAndWorldOrchestrator::IsEligibleForRaidRecruitment(const SoulSnapshot& snap)
{
    return !snap.isDead
        && !snap.inCombat
        && !snap.inBattleground
        && !snap.inDungeon
        && !snap.inRaid
        && snap.level >= kMinRaidRecruitmentLevel;
}

void MarketAndWorldOrchestrator::TrackDungeonOccupant(const ReaperCandidate& c, uint64_t nowMs)
{
    if (c.botGuid == 0)
        return;

    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_dungeonOccupants.find(c.botGuid);
    const bool protectedState = c.inCombat || c.inManagedRun;

    if (it == m_dungeonOccupants.end())
    {
        TrackedOccupant occ;
        occ.candidate = c;
        occ.isOrphan = !protectedState;
        occ.orphanSinceMs = protectedState ? 0u : nowMs;
        occ.lastSeenMs = nowMs;
        m_dungeonOccupants.emplace(c.botGuid, occ);
        return;
    }

    TrackedOccupant& occ = it->second;
    const bool locationOrLifeChanged =
        occ.candidate.mapId != c.mapId
        || occ.candidate.instanceId != c.instanceId
        || occ.candidate.isDead != c.isDead;

    if (protectedState)
    {
        occ.isOrphan = false;
        occ.orphanSinceMs = 0u;
    }
    else if (!occ.isOrphan || locationOrLifeChanged)
    {
        occ.isOrphan = true;
        occ.orphanSinceMs = nowMs;
    }

    occ.candidate = c;
    occ.lastSeenMs = nowMs;
}

void MarketAndWorldOrchestrator::RemoveDungeonOccupant(uint64_t botGuid)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_dungeonOccupants.erase(botGuid);
}

std::vector<uint64_t> MarketAndWorldOrchestrator::CollectOrphansToEvacuate(uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_hasSweptReaper && nowMs >= m_lastReaperSweepMs
        && (nowMs - m_lastReaperSweepMs) < static_cast<uint64_t>(m_config.orphanReaperIntervalMs))
    {
        return {};
    }

    m_hasSweptReaper = true;
    m_lastReaperSweepMs = nowMs;

    if (m_config.orphanReaperBatchSize == 0)
        return {};

    struct EligibleEntry
    {
        uint64_t botGuid;
        uint64_t orphanSinceMs;
    };

    std::vector<EligibleEntry> eligible;
    eligible.reserve(m_dungeonOccupants.size());

    for (const auto& kv : m_dungeonOccupants)
    {
        const TrackedOccupant& occ = kv.second;
        if (occ.candidate.inCombat || occ.candidate.inManagedRun || !occ.isOrphan)
            continue;

        if (nowMs < occ.orphanSinceMs)
            continue;

        const uint64_t timeoutMs = occ.candidate.isDead
            ? static_cast<uint64_t>(m_config.orphanDeadTimeoutMs)
            : static_cast<uint64_t>(m_config.orphanAliveTimeoutMs);

        if ((nowMs - occ.orphanSinceMs) >= timeoutMs)
            eligible.push_back(EligibleEntry{ occ.candidate.botGuid, occ.orphanSinceMs });
    }

    std::sort(eligible.begin(), eligible.end(), [](const EligibleEntry& a, const EligibleEntry& b)
    {
        if (a.orphanSinceMs != b.orphanSinceMs)
            return a.orphanSinceMs < b.orphanSinceMs;
        return a.botGuid < b.botGuid;
    });

    const size_t limit = (std::min)(eligible.size(), static_cast<size_t>(m_config.orphanReaperBatchSize));
    std::vector<uint64_t> out;
    out.reserve(limit);
    for (size_t i = 0; i < limit; ++i)
        out.push_back(eligible[i].botGuid);

    return out;
}

} // namespace Brain
} // namespace TortoiseBots
