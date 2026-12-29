#include "BrainManager.h"

#include "BrainConfig.h"
#include "DriveEngine.h"
#include "StrategyCompiler.h"

#include <algorithm>
#include <iomanip>
#include <locale>
#include <sstream>

namespace TortoiseBots
{
namespace Brain
{
namespace
{

constexpr uint64_t kMarketDecayIntervalMs = 300000ULL; // 5 minutes
constexpr uint64_t kChatPruneIntervalMs = 60000ULL;    // 1 minute

std::string EscapeJsonBasic(const std::string& input)
{
    std::string out;
    out.reserve(input.size() + 4);
    for (unsigned char c : input)
    {
        switch (c)
        {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c >= 0x20u && c != 0x7Fu)
                out += static_cast<char>(c);
            break;
        }
    }
    return out;
}

} // namespace

BrainManager& BrainManager::Instance()
{
    static BrainManager s_instance;
    return s_instance;
}

BrainManager::~BrainManager()
{
    Shutdown();
}

void BrainManager::Initialize(const LlmBrainConfig& cfg,
                              std::shared_ptr<IDecisionHttpTransport> transport)
{
    Shutdown();

    std::lock_guard<std::mutex> lock(m_mutex);
    m_cfg = cfg;
    SanitizeAndClampConfig(m_cfg);

    m_transport = std::move(transport);
    if (!m_budget)
        m_budget = std::make_shared<BudgetLedger>();

    m_budget->Configure(m_cfg);
    m_chatGuard.Configure(m_cfg);
    m_world.Configure(m_cfg);

    if (m_cfg.provider == RouterMode::LocalDrive)
        m_router = std::make_shared<LocalDriveRouter>();
    else
        m_router = std::make_shared<HttpExecutiveRouter>(m_cfg, m_transport, m_budget);

    if (m_cfg.enabled && m_cfg.provider != RouterMode::LocalDrive)
    {
        m_dispatcher = std::make_unique<AsyncRouterDispatcher>(
            m_router, m_cfg.maxInFlight, m_cfg.reservedInteractiveSlots);
    }

    m_lastMarketDecayMs = 0;
    m_lastChatPruneMs = 0;
    m_initialized = true;
}

void BrainManager::Shutdown()
{
    std::unique_ptr<AsyncRouterDispatcher> dispatcher;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        dispatcher = std::move(m_dispatcher);
        m_souls.clear();
        m_lastDecisionMs.clear();
        m_pendingDeltas.clear();
        m_initialized = false;
    }

    if (dispatcher)
        dispatcher->Stop();
}

bool BrainManager::IsEnabled() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_initialized && m_cfg.enabled;
}

LlmBrainConfig BrainManager::GetConfig() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_cfg;
}

void BrainManager::SetEnabled(bool enabled)
{
    std::unique_ptr<AsyncRouterDispatcher> stopDispatcher;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_cfg.enabled = enabled;
        if (!enabled)
        {
            stopDispatcher = std::move(m_dispatcher);
        }
        else if (m_cfg.provider != RouterMode::LocalDrive && !m_dispatcher && m_router)
        {
            m_dispatcher = std::make_unique<AsyncRouterDispatcher>(
                m_router, m_cfg.maxInFlight, m_cfg.reservedInteractiveSlots);
        }
    }
    if (stopDispatcher)
        stopDispatcher->Stop();
}

bool BrainManager::SetRouterMode(RouterMode mode)
{
    std::unique_ptr<AsyncRouterDispatcher> stopDispatcher;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_cfg.provider = mode;
        SanitizeAndClampConfig(m_cfg);
        if (m_cfg.provider != mode)
            return false; // endpoint validation fell back to LocalDrive

        if (m_cfg.provider == RouterMode::LocalDrive)
        {
            m_router = std::make_shared<LocalDriveRouter>();
            stopDispatcher = std::move(m_dispatcher);
        }
        else
        {
            m_router = std::make_shared<HttpExecutiveRouter>(m_cfg, m_transport, m_budget);
            stopDispatcher = std::move(m_dispatcher);
            if (m_cfg.enabled)
            {
                m_dispatcher = std::make_unique<AsyncRouterDispatcher>(
                    m_router, m_cfg.maxInFlight, m_cfg.reservedInteractiveSlots);
            }
        }
    }
    if (stopDispatcher)
        stopDispatcher->Stop();
    return true;
}

void BrainManager::Update(uint32_t /*diffMs*/, uint64_t nowMs, uint32_t /*humansOnline*/)
{
    bool enabled = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        enabled = m_initialized && m_cfg.enabled;
    }
    if (!enabled)
        return;

    DrainCompletedDecisions(nowMs);
    m_soulRuntime.ExpireStaleLeases(nowMs);

    bool doDecay = false;
    bool doPrune = false;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_lastMarketDecayMs == 0 || (nowMs >= m_lastMarketDecayMs && nowMs - m_lastMarketDecayMs >= kMarketDecayIntervalMs))
        {
            m_lastMarketDecayMs = nowMs;
            doDecay = true;
        }
        if (m_lastChatPruneMs == 0 || (nowMs >= m_lastChatPruneMs && nowMs - m_lastChatPruneMs >= kChatPruneIntervalMs))
        {
            m_lastChatPruneMs = nowMs;
            doPrune = true;
        }
    }

    if (doDecay)
        m_world.DecayMarketSignals();
    if (doPrune)
        m_chatGuard.PruneExpired(nowMs);
}

SoulSnapshot BrainManager::RegisterOrGetSoul(uint64_t botGuid,
                                             const std::string& name,
                                             uint8_t playerClass,
                                             uint8_t race,
                                             uint8_t team,
                                             uint8_t level)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_souls.find(botGuid);
    if (it != m_souls.end())
    {
        it->second.name = name;
        it->second.level = level;
        return it->second;
    }

    SoulSnapshot snap;
    snap.botGuid = botGuid;
    snap.name = name;
    snap.playerClass = playerClass;
    snap.race = race;
    snap.team = team;
    snap.level = level;
    snap.drives = DriveEngine::InitialDrivesFor(botGuid, playerClass, level);
    snap.lifeArc = DriveEngine::DeriveLifeArc(snap.drives, level, false);
    snap.tactics = DriveEngine::DeriveLocalTactics(snap.drives, IntentKind::Continue);
    snap.persona = DriveEngine::BuildSyntheticProfile(botGuid, playerClass, team);

    m_souls[botGuid] = snap;
    return snap;
}

void BrainManager::OnBotLogin(uint64_t botGuid,
                              const std::string& name,
                              uint8_t playerClass,
                              uint8_t race,
                              uint8_t team,
                              uint8_t level,
                              uint64_t nowMs)
{
    m_soulRuntime.BumpActorGeneration(botGuid);
    RegisterOrGetSoul(botGuid, name, playerClass, race, team, level);

    if (IsEnabled())
        RequestDecision(botGuid, false, nowMs);
}

void BrainManager::OnBotLogout(uint64_t botGuid)
{
    m_soulRuntime.BumpActorGeneration(botGuid);
    m_world.ReleaseBgSlot(botGuid);
    m_world.RemoveDungeonOccupant(botGuid);

    std::lock_guard<std::mutex> lock(m_mutex);
    m_pendingDeltas.erase(botGuid);
    m_lastDecisionMs.erase(botGuid);
}

void BrainManager::UpdateSnapshot(const SoulSnapshot& snap)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_souls[snap.botGuid] = snap;
}

void BrainManager::OnOutcome(const OutcomeEvent& ev)
{
    std::shared_ptr<IDecisionRouter> router;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_souls.find(ev.botGuid);
        if (it != m_souls.end())
        {
            DriveEngine::ApplyObservedOutcome(it->second.drives, ev);
            it->second.lifeArc = DriveEngine::DeriveLifeArc(it->second.drives, it->second.level, it->second.xpLocked);
            if (ev.kind == OutcomeKind::XpGained || ev.kind == OutcomeKind::QuestComplete || ev.kind == OutcomeKind::DungeonBossKill)
                it->second.minutesSinceProgress = 0;
        }
        router = m_router;
    }

    if (router)
        router->ObserveOutcome(ev);
}

void BrainManager::OnAuctionEvent(const AuctionOutcomeEvent& ev)
{
    m_world.RecordAuctionOutcome(ev);

    std::shared_ptr<IDecisionRouter> router;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        router = m_router;
    }
    if (router)
        router->ObserveAuction(ev);
}

bool BrainManager::OnIncomingChat(uint64_t botGuid,
                                  uint64_t speakerGuid,
                                  const std::string& speakerName,
                                  const std::string& rawMessage,
                                  MemoryAudience audience,
                                  bool isBotSpeaker,
                                  uint32_t chainDepth,
                                  uint64_t nowMs)
{
    if (!IsEnabled())
        return false;

    const std::string folded = ChatGuard::NormalizeAndFoldClientText(rawMessage, 220);
    if (folded.empty() || ChatGuard::IsNativeReadyCheckNoise(folded))
        return false;

    if (audience != MemoryAudience::PrivateWhisper && m_chatGuard.ConsumeSyntheticSay(botGuid, folded, nowMs))
        return false;

    std::string rejectReason;
    const bool isWhisper = (audience == MemoryAudience::PrivateWhisper);
    if (!m_chatGuard.CanReplyToPlayer(botGuid, speakerGuid, isWhisper, isBotSpeaker, chainDepth, nowMs, rejectReason))
        return false;

    // Never allow self-originated events to claim PrivateWhisper audience.
    MemoryAudience effectiveAudience = audience;
    if (isWhisper && (speakerGuid == 0 || speakerGuid == botGuid))
        effectiveAudience = MemoryAudience::Public;

    MemoryEntry mem;
    mem.botGuid = botGuid;
    mem.peerGuid = speakerGuid;
    mem.audience = effectiveAudience;
    mem.speaker = speakerName;
    mem.content = folded;
    mem.importance = isWhisper ? 4 : 2;
    mem.timestampMs = nowMs;
    m_soulRuntime.AddMemory(mem);

    InboxEvent ev;
    ev.botGuid = botGuid;
    ev.actorGuid = speakerGuid;
    ev.coalescingKey = ChatGuard::HashTextFnv1a(folded);
    ev.priority = isWhisper ? EventPriority::Interactive : EventPriority::Social;
    ev.audience = effectiveAudience;
    ev.kind = isWhisper ? "whisper" : "chat";
    ev.payload = folded;
    ev.enqueuedAtMs = nowMs;
    m_soulRuntime.EnqueueEvent(ev, nowMs);

    m_chatGuard.RecordReplyEmitted(botGuid, speakerGuid, isWhisper, nowMs);
    return RequestDecision(botGuid, !isBotSpeaker && isWhisper, nowMs);
}

bool BrainManager::RequestDecision(uint64_t botGuid, bool interactive, uint64_t nowMs)
{
    SoulSnapshot snap;
    uint64_t decisionId = 0;
    RouterMode mode = RouterMode::LocalDrive;
    bool enabled = false;
    uint32_t decisionIntervalMs = 60000;
    bool useDispatcher = false;

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_initialized || !m_cfg.enabled)
            return false;

        auto it = m_souls.find(botGuid);
        if (it == m_souls.end())
            return false;

        auto lastIt = m_lastDecisionMs.find(botGuid);
        if (!interactive && lastIt != m_lastDecisionMs.end() && nowMs >= lastIt->second &&
            (nowMs - lastIt->second) < m_cfg.decisionIntervalMs)
        {
            return false;
        }

        snap = it->second;
        decisionId = m_nextDecisionId++;
        mode = m_cfg.provider;
        enabled = m_cfg.enabled;
        decisionIntervalMs = m_cfg.decisionIntervalMs;
        useDispatcher = (m_dispatcher != nullptr);
        m_lastDecisionMs[botGuid] = nowMs;
    }

    (void)enabled;
    (void)decisionIntervalMs;

    if (mode == RouterMode::LocalDrive || !useDispatcher)
    {
        LocalDriveRouter local;
        DecisionResult result = local.Decide(snap, {}, decisionId, nowMs);
        std::lock_guard<std::mutex> lock(m_mutex);
        ApplyDecisionLocked(botGuid, result, nowMs);
        return true;
    }

    const MemoryAudience queryAudience = interactive ? MemoryAudience::PrivateWhisper : MemoryAudience::Public;
    const std::vector<MemoryEntry> context = m_soulRuntime.QueryMemories(botGuid, queryAudience, 0, 8);

    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_dispatcher)
        return false;
    return m_dispatcher->Submit(snap, context, interactive, decisionId, nowMs);
}

uint32_t BrainManager::DrainCompletedDecisions(uint64_t nowMs)
{
    std::vector<std::pair<uint64_t, DecisionResult>> completed;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_dispatcher)
            return 0;
        completed = m_dispatcher->DrainCompleted();
    }

    if (completed.empty())
        return 0;

    std::lock_guard<std::mutex> lock(m_mutex);
    uint32_t applied = 0;
    for (const auto& item : completed)
    {
        ApplyDecisionLocked(item.first, item.second, nowMs);
        ++applied;
    }
    return applied;
}

void BrainManager::ApplyDecisionLocked(uint64_t botGuid, const DecisionResult& result, uint64_t nowMs)
{
    if (!m_soulRuntime.TryConsumePermit(result.decisionId, nowMs))
        return;

    auto it = m_souls.find(botGuid);
    if (it == m_souls.end())
        return;

    if (result.fromFallback)
        ++m_totalFallbacks;

    if (!result.ok)
        return;

    it->second.currentIntent = result.intent;
    it->second.tactics = result.tactics;
    it->second.tactics.pricingBiasPct = m_world.ComputePricingBiasPct(0);

    const StrategyDelta delta = StrategyCompiler::CompileIntentToDelta(
        result.intent, it->second.tactics, it->second.inGroup, it->second.inDungeon);
    if (!delta.empty())
        m_pendingDeltas[botGuid] = delta;

    const uint64_t activityId = m_nextLeaseActivityId++;
    m_soulRuntime.IssueLease(botGuid, activityId, 0, result.intent, result.providerTag, nowMs, m_cfg.decisionIntervalMs);
    ++m_totalDecisionsApplied;
}

bool BrainManager::ConsumePendingStrategyDelta(uint64_t botGuid, StrategyDelta& outDelta)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_pendingDeltas.find(botGuid);
    if (it == m_pendingDeltas.end())
        return false;

    outDelta = std::move(it->second);
    m_pendingDeltas.erase(it);
    return !outDelta.empty();
}

std::vector<uint64_t> BrainManager::CollectOrphanEvacuations(uint64_t nowMs)
{
    return m_world.CollectOrphansToEvacuate(nowMs);
}

std::string BrainManager::BuildStatusSummary(uint64_t nowMs) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const BudgetLedger::DailyStats budget = m_budget ? m_budget->GetDailyStats(nowMs) : BudgetLedger::DailyStats{};
    const MarketAndWorldOrchestrator::AuctionTelemetry ah = m_world.GetAuctionTelemetry();

    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(4);
    oss << "LlmBrain: " << (m_cfg.enabled ? "ENABLED" : "DISABLED")
        << " | mode=" << RouterModeToString(m_cfg.provider)
        << " | souls=" << m_souls.size()
        << " | decisions=" << m_totalDecisionsApplied
        << " | fallbacks=" << m_totalFallbacks
        << " | bg=" << m_world.ActiveBgBotCount() << "/" << m_cfg.maxActiveBgBots
        << " | ahSales=" << ah.playerSales << " (ahBotIgnored=" << ah.ahBotIgnored << ")"
        << " | budget=$" << budget.spentUsd << "/$" << budget.budgetUsd
        << " | breaker=" << (budget.breakerOpen ? "OPEN" : "closed");
    return oss.str();
}

std::string BrainManager::BuildSoulInspectorJson(uint64_t botGuid, uint64_t nowMs) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_souls.find(botGuid);
    if (it == m_souls.end())
        return "{\"found\":false}";

    const SoulSnapshot& s = it->second;
    const auto activeLease = m_soulRuntime.GetActiveLease(botGuid);
    const auto receipts = m_soulRuntime.GetRecentReceipts(botGuid);
    const BudgetLedger::DailyStats budget = m_budget ? m_budget->GetDailyStats(nowMs) : BudgetLedger::DailyStats{};

    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(3);
    oss << "{"
        << "\"found\":true"
        << ",\"bot_guid\":" << s.botGuid
        << ",\"name\":\"" << EscapeJsonBasic(s.name) << "\""
        << ",\"level\":" << static_cast<unsigned int>(s.level)
        << ",\"life_arc\":\"" << LifeArcToString(s.lifeArc) << "\""
        << ",\"intent\":\"" << IntentKindToString(s.currentIntent) << "\""
        << ",\"stance\":\"" << StancePresetToString(s.tactics.stance) << "\""
        << ",\"rp_intensity\":" << static_cast<unsigned int>(s.persona.rpIntensity)
        << ",\"drives\":{"
        << "\"progression\":" << s.drives.progression
        << ",\"wealth\":" << s.drives.wealth
        << ",\"pvp\":" << s.drives.pvp
        << ",\"pve_group\":" << s.drives.pveGroup
        << ",\"social_guild\":" << s.drives.socialGuild
        << ",\"chill_explore\":" << s.drives.chillExplore
        << "}"
        << ",\"active_lease\":" << (activeLease ? ("\"" + LeaseStateToString(activeLease->state) + "\"") : "null")
        << ",\"recent_receipts\":" << receipts.size()
        << ",\"budget_spent_usd\":" << budget.spentUsd
        << ",\"breaker_open\":" << (budget.breakerOpen ? "true" : "false")
        << "}";
    return oss.str();
}

} // namespace Brain
} // namespace TortoiseBots
