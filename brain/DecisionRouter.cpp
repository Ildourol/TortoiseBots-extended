#include "DecisionRouter.h"

#include "BrainConfig.h"
#include "BudgetLedger.h"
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

constexpr double kEstimatedDecisionCostUsd = 0.001;
constexpr size_t kMaxBotNameChars = 32;
constexpr size_t kMaxPersonaFieldChars = 48;
constexpr size_t kMaxSpeakerChars = 32;
constexpr size_t kMaxMemoryContentChars = 240;
constexpr size_t kMaxOutcomeDetailChars = 160;
constexpr size_t kMaxCompletedBufferFactor = 8;
constexpr size_t kMinCompletedBufferCap = 64;

const char* IntentToString(IntentKind intent)
{
    switch (intent)
    {
    case IntentKind::Continue:     return "continue";
    case IntentKind::Quest:        return "quest";
    case IntentKind::Grind:        return "grind";
    case IntentKind::Gather:       return "gather";
    case IntentKind::Dungeon:      return "dungeon";
    case IntentKind::Raid:         return "raid";
    case IntentKind::Battleground: return "battleground";
    case IntentKind::AhErrand:     return "ah_errand";
    case IntentKind::Social:       return "social";
    case IntentKind::Rest:         return "rest";
    case IntentKind::Explore:      return "explore";
    }
    return "continue";
}

const char* LifeArcToString(LifeArc arc)
{
    switch (arc)
    {
    case LifeArc::Leveler:         return "leveler";
    case LifeArc::GathererCrafter: return "gatherer_crafter";
    case LifeArc::PvpCompetitor:   return "pvp_competitor";
    case LifeArc::DungeonDelver:   return "dungeon_delver";
    case LifeArc::SocialExplorer:  return "social_explorer";
    case LifeArc::MarketTrader:    return "market_trader";
    }
    return "leveler";
}

const char* StanceToString(StancePreset stance)
{
    switch (stance)
    {
    case StancePreset::Balanced:   return "balanced";
    case StancePreset::Aggressive: return "aggressive";
    case StancePreset::Cautious:   return "cautious";
    case StancePreset::Economic:   return "economic";
    case StancePreset::Social:     return "social";
    case StancePreset::PvpFocused: return "pvp_focused";
    }
    return "balanced";
}

const char* AudienceToString(MemoryAudience audience)
{
    switch (audience)
    {
    case MemoryAudience::Public:         return "public";
    case MemoryAudience::Group:          return "group";
    case MemoryAudience::Guild:          return "guild";
    case MemoryAudience::PrivateWhisper: return "private_whisper";
    }
    return "public";
}

const char* OutcomeToString(OutcomeKind kind)
{
    switch (kind)
    {
    case OutcomeKind::XpGained:        return "xp_gained";
    case OutcomeKind::GoldDelta:       return "gold_delta";
    case OutcomeKind::Death:           return "death";
    case OutcomeKind::BgWin:           return "bg_win";
    case OutcomeKind::BgLoss:          return "bg_loss";
    case OutcomeKind::DungeonBossKill: return "dungeon_boss_kill";
    case OutcomeKind::DungeonWipe:     return "dungeon_wipe";
    case OutcomeKind::QuestComplete:   return "quest_complete";
    case OutcomeKind::AuctionSold:     return "auction_sold";
    case OutcomeKind::AuctionExpired:  return "auction_expired";
    case OutcomeKind::GatherSuccess:   return "gather_success";
    case OutcomeKind::Stagnation:      return "stagnation";
    }
    return "stagnation";
}

// Truncate without splitting a multi-byte UTF-8 sequence.
std::string TruncateUtf8(const std::string& input, size_t maxBytes)
{
    if (input.size() <= maxBytes)
        return input;

    size_t end = maxBytes;
    while (end > 0 && (static_cast<unsigned char>(input[end]) & 0xC0u) == 0x80u)
        --end;

    return input.substr(0, end);
}

std::string EscapeJsonString(const std::string& input)
{
    std::string out;
    out.reserve(input.size() + 8);

    static const char kHex[] = "0123456789abcdef";
    for (unsigned char c : input)
    {
        switch (c)
        {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20u)
            {
                out += "\\u00";
                out += kHex[(c >> 4) & 0x0Fu];
                out += kHex[c & 0x0Fu];
            }
            else
            {
                out += static_cast<char>(c);
            }
            break;
        }
    }
    return out;
}

std::string JsonQuoted(const std::string& input, size_t maxBytes)
{
    return "\"" + EscapeJsonString(TruncateUtf8(input, maxBytes)) + "\"";
}

std::string ResolveBaseUrl(const LlmBrainConfig& cfg)
{
    if (cfg.provider == RouterMode::ExternalRouter)
        return cfg.sidecarUrl;
    if (cfg.provider == RouterMode::OpenAiCompat)
        return cfg.baseUrl;
    return std::string();
}

std::string ResolveTokenEnvVar(const LlmBrainConfig& cfg)
{
    if (cfg.provider == RouterMode::ExternalRouter)
        return cfg.tokenEnvVar;
    if (cfg.provider == RouterMode::OpenAiCompat)
        return cfg.apiKeyEnvVar;
    return std::string();
}

std::string JoinEndpointUrl(const std::string& base, const char* path)
{
    if (base.empty())
        return std::string();

    std::string result = base;
    while (!result.empty() && result.back() == '/')
        result.pop_back();

    result += path;
    return result;
}

std::string FormatMemoryEntryJson(const MemoryEntry& entry)
{
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << "{"
        << "\"id\":" << entry.id
        << ",\"peer_guid\":" << entry.peerGuid
        << ",\"audience\":\"" << AudienceToString(entry.audience) << "\""
        << ",\"speaker\":" << JsonQuoted(entry.speaker, kMaxSpeakerChars)
        << ",\"content\":" << JsonQuoted(entry.content, kMaxMemoryContentChars)
        << ",\"importance\":" << static_cast<unsigned int>(entry.importance)
        << ",\"timestamp_ms\":" << entry.timestampMs
        << "}";
    return oss.str();
}

std::string BuildOutcomePayloadJson(const OutcomeEvent& ev, size_t maxBytes)
{
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(4);
    oss << "{"
        << "\"schema\":\"v3_outcome\""
        << ",\"bot_guid\":" << ev.botGuid
        << ",\"kind\":\"" << OutcomeToString(ev.kind) << "\""
        << ",\"magnitude\":" << ev.magnitude
        << ",\"timestamp_ms\":" << ev.timestampMs
        << ",\"detail\":" << JsonQuoted(ev.detail, kMaxOutcomeDetailChars)
        << "}";

    std::string json = oss.str();
    if (json.size() <= maxBytes)
        return json;

    // Fallback without detail field if strictly capped.
    std::ostringstream minimal;
    minimal.imbue(std::locale::classic());
    minimal << std::fixed << std::setprecision(4);
    minimal << "{"
            << "\"schema\":\"v3_outcome\""
            << ",\"bot_guid\":" << ev.botGuid
            << ",\"kind\":\"" << OutcomeToString(ev.kind) << "\""
            << ",\"magnitude\":" << ev.magnitude
            << ",\"timestamp_ms\":" << ev.timestampMs
            << "}";
    std::string minJson = minimal.str();
    return (minJson.size() <= maxBytes) ? minJson : std::string("{}");
}

std::string BuildAuctionPayloadJson(const AuctionOutcomeEvent& ev, size_t maxBytes)
{
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << "{"
        << "\"schema\":\"v3_auction_outcome\""
        << ",\"item_entry\":" << ev.itemEntry
        << ",\"seller_guid\":" << ev.sellerGuid
        << ",\"seller_is_ah_bot\":" << (ev.sellerIsAhBot ? "true" : "false")
        << ",\"sold\":" << (ev.sold ? "true" : "false")
        << ",\"unit_price_copper\":" << ev.unitPriceCopper
        << ",\"stack_count\":" << ev.stackCount
        << ",\"timestamp_ms\":" << ev.timestampMs
        << "}";

    std::string json = oss.str();
    return (json.size() <= maxBytes) ? json : std::string("{}");
}

bool HasInteractiveContext(const std::vector<MemoryEntry>& context)
{
    for (const MemoryEntry& entry : context)
    {
        if (entry.audience == MemoryAudience::PrivateWhisper || entry.importance >= 4)
            return true;
    }
    return false;
}

} // namespace

std::string BuildDecisionPayloadJson(const SoulSnapshot& snap,
                                     const std::vector<MemoryEntry>& context,
                                     uint64_t decisionId,
                                     size_t maxBytes)
{
    if (maxBytes < 2)
        return std::string();

    std::ostringstream head;
    head.imbue(std::locale::classic());
    head << std::fixed << std::setprecision(3);
    head << "{"
         << "\"schema\":\"v3_decide\""
         << ",\"decision_id\":" << decisionId
         << ",\"bot\":{"
         << "\"guid\":" << snap.botGuid
         << ",\"name\":" << JsonQuoted(snap.name, kMaxBotNameChars)
         << ",\"level\":" << static_cast<unsigned int>(snap.level)
         << ",\"class\":" << static_cast<unsigned int>(snap.playerClass)
         << ",\"race\":" << static_cast<unsigned int>(snap.race)
         << ",\"team\":" << static_cast<unsigned int>(snap.team)
         << ",\"zone_id\":" << snap.zoneId
         << ",\"map_id\":" << snap.mapId
         << ",\"instance_id\":" << snap.instanceId
         << ",\"money_copper\":" << snap.moneyCopper
         << ",\"in_combat\":" << (snap.inCombat ? "true" : "false")
         << ",\"in_group\":" << (snap.inGroup ? "true" : "false")
         << ",\"in_raid\":" << (snap.inRaid ? "true" : "false")
         << ",\"in_dungeon\":" << (snap.inDungeon ? "true" : "false")
         << ",\"in_battleground\":" << (snap.inBattleground ? "true" : "false")
         << ",\"is_dead\":" << (snap.isDead ? "true" : "false")
         << ",\"near_auctioneer\":" << (snap.nearAuctioneer ? "true" : "false")
         << ",\"has_surplus_trade_goods\":" << (snap.hasSurplusTradeGoods ? "true" : "false")
         << ",\"xp_locked\":" << (snap.xpLocked ? "true" : "false")
         << ",\"minutes_since_progress\":" << snap.minutesSinceProgress
         << ",\"life_arc\":\"" << LifeArcToString(snap.lifeArc) << "\""
         << ",\"current_intent\":\"" << IntentToString(snap.currentIntent) << "\""
         << ",\"drives\":{"
         << "\"progression\":" << snap.drives.progression
         << ",\"wealth\":" << snap.drives.wealth
         << ",\"pvp\":" << snap.drives.pvp
         << ",\"pve_group\":" << snap.drives.pveGroup
         << ",\"social_guild\":" << snap.drives.socialGuild
         << ",\"chill_explore\":" << snap.drives.chillExplore
         << "}"
         << ",\"tactics\":{"
         << "\"stance\":\"" << StanceToString(snap.tactics.stance) << "\""
         << ",\"risk_tolerance\":" << snap.tactics.riskTolerance
         << ",\"aggression\":" << snap.tactics.aggression
         << ",\"grouping_bias\":" << snap.tactics.groupingBias
         << ",\"flee_threshold_hp_pct\":" << snap.tactics.fleeThresholdHpPct
         << ",\"pricing_bias_pct\":" << snap.tactics.pricingBiasPct
         << "}"
         << ",\"persona\":{"
         << "\"region\":" << JsonQuoted(snap.persona.region, kMaxPersonaFieldChars)
         << ",\"utc_offset_minutes\":" << snap.persona.utcOffsetMinutes
         << ",\"active_start_hour\":" << static_cast<unsigned int>(snap.persona.activeStartHour)
         << ",\"active_end_hour\":" << static_cast<unsigned int>(snap.persona.activeEndHour)
         << ",\"rp_intensity\":" << static_cast<unsigned int>(snap.persona.rpIntensity)
         << ",\"chat_cadence\":" << static_cast<unsigned int>(snap.persona.chatCadence)
         << ",\"helpfulness\":" << static_cast<unsigned int>(snap.persona.helpfulness)
         << ",\"preferred_role\":" << JsonQuoted(snap.persona.preferredRole, kMaxPersonaFieldChars)
         << ",\"preferred_content\":" << JsonQuoted(snap.persona.preferredContent, kMaxPersonaFieldChars)
         << ",\"archetype\":" << JsonQuoted(snap.persona.archetype, kMaxPersonaFieldChars)
         << "}"
         << "}"
         << ",\"context\":[";

    const std::string header = head.str();
    static const std::string kTailFull = "]}";
    static const std::string kTailTruncated = "],\"context_truncated\":true}";

    if (header.size() + kTailFull.size() > maxBytes)
    {
        // Minimal valid payload when maxBytes is very small.
        std::ostringstream minimal;
        minimal.imbue(std::locale::classic());
        minimal << "{"
                << "\"decision_id\":" << decisionId
                << ",\"bot_guid\":" << snap.botGuid
                << ",\"level\":" << static_cast<unsigned int>(snap.level)
                << ",\"zone_id\":" << snap.zoneId
                << ",\"current_intent\":\"" << IntentToString(snap.currentIntent) << "\""
                << ",\"truncated\":true}";
        std::string minJson = minimal.str();
        return (minJson.size() <= maxBytes) ? minJson : std::string("{}");
    }

    std::string out = header;
    bool truncated = false;
    bool firstEntry = true;

    for (const MemoryEntry& entry : context)
    {
        std::string itemJson = FormatMemoryEntryJson(entry);
        const size_t sepLen = firstEntry ? 0 : 1;
        // Reserve room for kTailTruncated so switching tails on overflow still fits.
        if (out.size() + sepLen + itemJson.size() + kTailTruncated.size() > maxBytes)
        {
            truncated = true;
            break;
        }
        if (!firstEntry)
            out += ',';
        out += itemJson;
        firstEntry = false;
    }

    out += truncated ? kTailTruncated : kTailFull;
    return out;
}

// ============================================================================
// LocalDriveRouter
// ============================================================================

DecisionResult LocalDriveRouter::Decide(const SoulSnapshot& snap,
                                        const std::vector<MemoryEntry>& /*context*/,
                                        uint64_t decisionId,
                                        uint64_t nowMs)
{
    DecisionResult result;
    result.ok = true;
    result.fromFallback = false;
    result.decisionId = decisionId;
    result.intent = DriveEngine::SelectLocalIntent(snap, nowMs);
    result.tactics = DriveEngine::DeriveLocalTactics(snap.drives, result.intent);
    result.confidence = 1.0f;
    result.reason = "local_drive";
    result.providerTag = "local_drive";
    result.expiresAtMs = nowMs + 60000ULL;
    return result;
}

bool LocalDriveRouter::ObserveOutcome(const OutcomeEvent& /*ev*/)
{
    return true;
}

bool LocalDriveRouter::ObserveAuction(const AuctionOutcomeEvent& /*ev*/)
{
    return true;
}

// ============================================================================
// HttpExecutiveRouter
// ============================================================================

HttpExecutiveRouter::HttpExecutiveRouter(LlmBrainConfig cfg,
                                         std::shared_ptr<IDecisionHttpTransport> transport,
                                         std::shared_ptr<BudgetLedger> budget)
    : m_cfg(std::move(cfg))
    , m_transport(std::move(transport))
    , m_budget(std::move(budget))
{
}

DecisionResult HttpExecutiveRouter::FallbackOrError(const SoulSnapshot& snap,
                                                    const std::vector<MemoryEntry>& context,
                                                    uint64_t decisionId,
                                                    uint64_t nowMs,
                                                    const char* reasonTag)
{
    if (m_cfg.failOpenToLocalDrive)
    {
        DecisionResult fb = m_fallback.Decide(snap, context, decisionId, nowMs);
        fb.fromFallback = true;
        fb.reason = reasonTag;
        return fb;
    }

    DecisionResult err;
    err.ok = false;
    err.fromFallback = false;
    err.decisionId = decisionId;
    err.intent = snap.currentIntent;
    err.tactics = snap.tactics;
    err.confidence = 0.0f;
    err.reason = reasonTag;
    err.providerTag = "http_router";
    err.expiresAtMs = nowMs;
    return err;
}

DecisionResult HttpExecutiveRouter::Decide(const SoulSnapshot& snap,
                                           const std::vector<MemoryEntry>& context,
                                           uint64_t decisionId,
                                           uint64_t nowMs)
{
    if (!m_cfg.enabled || m_cfg.provider == RouterMode::LocalDrive)
        return m_fallback.Decide(snap, context, decisionId, nowMs);

    if (!m_transport)
        return FallbackOrError(snap, context, decisionId, nowMs, "missing_transport");

    const std::string url = JoinEndpointUrl(ResolveBaseUrl(m_cfg), "/v3/decide");
    std::string urlErr;
    if (!ValidateEndpointUrl(url, m_cfg.allowRemoteEndpoints, urlErr))
        return FallbackOrError(snap, context, decisionId, nowMs, "endpoint_disallowed");

    const bool interactive = HasInteractiveContext(context);
    BudgetLedger::Reservation reservation;

    if (m_budget)
    {
        if (m_budget->IsCircuitBreakerOpen(nowMs))
            return FallbackOrError(snap, context, decisionId, nowMs, "circuit_open");

        reservation = m_budget->TryReserve(kEstimatedDecisionCostUsd, interactive, nowMs);
        if (!reservation.active)
            return FallbackOrError(snap, context, decisionId, nowMs, "budget_denied");
    }

    HttpRequest req;
    req.url = url;
    req.bearerToken = ReadSecretFromEnv(ResolveTokenEnvVar(m_cfg));
    req.jsonBody = BuildDecisionPayloadJson(snap, context, decisionId, m_cfg.maxPayloadBytes);
    req.timeoutMs = m_cfg.timeoutMs;
    req.maxResponseBytes = m_cfg.maxPayloadBytes;

    const HttpResponse resp = m_transport->PostJson(req);
    req.bearerToken.clear();

    if (!resp.error.empty() || resp.statusCode < 200 || resp.statusCode >= 300)
    {
        if (m_budget)
        {
            if (reservation.active)
                m_budget->ReleaseReservation(reservation.id);
            m_budget->RecordProviderHttpError(resp.statusCode, nowMs);
        }
        return FallbackOrError(snap, context, decisionId, nowMs, "http_error");
    }

    if (m_budget)
    {
        if (reservation.active)
            m_budget->CommitReservation(reservation.id, kEstimatedDecisionCostUsd, 0, 0, nowMs);
        m_budget->RecordProviderSuccess();
    }

    DecisionResult parsed;
    std::string parseErr;
    if (!StrategyCompiler::ParseAndValidateDecisionJson(resp.body, m_cfg, parsed, parseErr))
        return FallbackOrError(snap, context, decisionId, nowMs, "invalid_schema");

    if (m_cfg.strictSchemaRequired && !parsed.ok)
        return FallbackOrError(snap, context, decisionId, nowMs, "schema_rejected");

    if (parsed.confidence < m_cfg.minConfidence)
        return FallbackOrError(snap, context, decisionId, nowMs, "low_confidence");

    parsed.fromFallback = false;
    parsed.decisionId = decisionId;
    if (parsed.providerTag.empty())
        parsed.providerTag = (m_cfg.provider == RouterMode::ExternalRouter) ? "external_router" : "openai_compat";
    if (parsed.expiresAtMs == 0)
        parsed.expiresAtMs = nowMs + m_cfg.decisionIntervalMs;

    return parsed;
}

bool HttpExecutiveRouter::ObserveOutcome(const OutcomeEvent& ev)
{
    if (!m_cfg.enabled || m_cfg.provider == RouterMode::LocalDrive || !m_transport)
        return m_fallback.ObserveOutcome(ev);

    const std::string url = JoinEndpointUrl(ResolveBaseUrl(m_cfg), "/v3/outcome");
    std::string urlErr;
    if (!ValidateEndpointUrl(url, m_cfg.allowRemoteEndpoints, urlErr))
        return false;

    if (m_budget && m_budget->IsCircuitBreakerOpen(ev.timestampMs))
        return false;

    HttpRequest req;
    req.url = url;
    req.bearerToken = ReadSecretFromEnv(ResolveTokenEnvVar(m_cfg));
    req.jsonBody = BuildOutcomePayloadJson(ev, m_cfg.maxPayloadBytes);
    req.timeoutMs = m_cfg.timeoutMs;
    req.maxResponseBytes = 4096;

    const HttpResponse resp = m_transport->PostJson(req);
    req.bearerToken.clear();

    const bool ok = resp.error.empty() && resp.statusCode >= 200 && resp.statusCode < 300;
    if (m_budget)
    {
        if (ok)
            m_budget->RecordProviderSuccess();
        else
            m_budget->RecordProviderHttpError(resp.statusCode, ev.timestampMs);
    }
    return ok;
}

bool HttpExecutiveRouter::ObserveAuction(const AuctionOutcomeEvent& ev)
{
    if (!m_cfg.enabled || m_cfg.provider == RouterMode::LocalDrive || !m_transport)
        return m_fallback.ObserveAuction(ev);

    const std::string url = JoinEndpointUrl(ResolveBaseUrl(m_cfg), "/v3/auction_outcome");
    std::string urlErr;
    if (!ValidateEndpointUrl(url, m_cfg.allowRemoteEndpoints, urlErr))
        return false;

    if (m_budget && m_budget->IsCircuitBreakerOpen(ev.timestampMs))
        return false;

    HttpRequest req;
    req.url = url;
    req.bearerToken = ReadSecretFromEnv(ResolveTokenEnvVar(m_cfg));
    req.jsonBody = BuildAuctionPayloadJson(ev, m_cfg.maxPayloadBytes);
    req.timeoutMs = m_cfg.timeoutMs;
    req.maxResponseBytes = 4096;

    const HttpResponse resp = m_transport->PostJson(req);
    req.bearerToken.clear();

    const bool ok = resp.error.empty() && resp.statusCode >= 200 && resp.statusCode < 300;
    if (m_budget)
    {
        if (ok)
            m_budget->RecordProviderSuccess();
        else
            m_budget->RecordProviderHttpError(resp.statusCode, ev.timestampMs);
    }
    return ok;
}

// ============================================================================
// AsyncRouterDispatcher
// ============================================================================

AsyncRouterDispatcher::AsyncRouterDispatcher(std::shared_ptr<IDecisionRouter> router,
                                             uint32_t maxInFlight,
                                             uint32_t reservedInteractiveSlots)
    : m_router(std::move(router))
    , m_maxInFlight((std::max)(static_cast<uint32_t>(1u), maxInFlight))
    , m_reservedInteractiveSlots((std::min)(reservedInteractiveSlots, (std::max)(static_cast<uint32_t>(1u), maxInFlight)))
{
    Start();
}

AsyncRouterDispatcher::~AsyncRouterDispatcher()
{
    Stop();
}

void AsyncRouterDispatcher::Start()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_running)
        return;

    m_running = true;
    m_worker = std::thread(&AsyncRouterDispatcher::WorkerLoop, this);
}

void AsyncRouterDispatcher::Stop()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_running)
            return;
        m_running = false;
    }
    m_cv.notify_all();

    if (m_worker.joinable())
        m_worker.join();
}

bool AsyncRouterDispatcher::Submit(const SoulSnapshot& snap,
                                   const std::vector<MemoryEntry>& context,
                                   bool interactive,
                                   uint64_t decisionId,
                                   uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_running || !m_router)
    {
        m_droppedCount.fetch_add(1, std::memory_order_relaxed);
        return false;
    }

    const size_t totalQueued = m_interactiveQueue.size() + m_backgroundQueue.size();
    const size_t activeAndQueued = totalQueued + m_inFlightCount;
    const size_t bgCap = (m_maxInFlight > m_reservedInteractiveSlots)
                             ? static_cast<size_t>(m_maxInFlight - m_reservedInteractiveSlots)
                             : 0u;

    const bool allowed = interactive ? (activeAndQueued < m_maxInFlight)
                                     : (activeAndQueued < bgCap);
    if (!allowed)
    {
        m_droppedCount.fetch_add(1, std::memory_order_relaxed);
        return false;
    }

    PendingRequest req;
    req.snap = snap;
    req.context = context;
    req.interactive = interactive;
    req.decisionId = decisionId;
    req.nowMs = nowMs;

    if (interactive)
        m_interactiveQueue.push_back(std::move(req));
    else
        m_backgroundQueue.push_back(std::move(req));

    m_pendingCount.store(totalQueued + 1, std::memory_order_relaxed);
    m_cv.notify_one();
    return true;
}

std::vector<std::pair<uint64_t, DecisionResult>> AsyncRouterDispatcher::DrainCompleted()
{
    std::vector<std::pair<uint64_t, DecisionResult>> out;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        out.swap(m_completed);
    }
    return out;
}

size_t AsyncRouterDispatcher::PendingCount() const
{
    return m_pendingCount.load(std::memory_order_relaxed);
}

size_t AsyncRouterDispatcher::DroppedCount() const
{
    return m_droppedCount.load(std::memory_order_relaxed);
}

void AsyncRouterDispatcher::WorkerLoop()
{
    const size_t maxCompletedBuffer = (std::max)(kMinCompletedBufferCap,
                                                 static_cast<size_t>(m_maxInFlight) * kMaxCompletedBufferFactor);

    while (true)
    {
        PendingRequest req;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this]() {
                return !m_running || !m_interactiveQueue.empty() || !m_backgroundQueue.empty();
            });

            if (!m_running && m_interactiveQueue.empty() && m_backgroundQueue.empty())
                return;

            if (!m_interactiveQueue.empty())
            {
                req = std::move(m_interactiveQueue.front());
                m_interactiveQueue.pop_front();
            }
            else
            {
                req = std::move(m_backgroundQueue.front());
                m_backgroundQueue.pop_front();
            }

            ++m_inFlightCount;
            m_pendingCount.store(m_interactiveQueue.size() + m_backgroundQueue.size(), std::memory_order_relaxed);
        }

        DecisionResult result;
        if (m_router)
        {
            result = m_router->Decide(req.snap, req.context, req.decisionId, req.nowMs);
        }
        else
        {
            result.ok = false;
            result.fromFallback = true;
            result.decisionId = req.decisionId;
            result.reason = "router_null";
        }

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_inFlightCount > 0)
                --m_inFlightCount;

            if (m_completed.size() < maxCompletedBuffer)
                m_completed.emplace_back(req.snap.botGuid, std::move(result));
            else
                m_droppedCount.fetch_add(1, std::memory_order_relaxed);
        }
    }
}

} // namespace Brain
} // namespace TortoiseBots
