#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace TortoiseBots
{
namespace Brain
{

enum class RouterMode : uint8_t
{
    LocalDrive = 0,
    OpenAiCompat = 1,
    ExternalRouter = 2
};

enum class LifeArc : uint8_t
{
    Leveler = 0,
    GathererCrafter = 1,
    PvpCompetitor = 2,
    DungeonDelver = 3,
    SocialExplorer = 4,
    MarketTrader = 5
};

enum class IntentKind : uint8_t
{
    Continue = 0,
    Quest = 1,
    Grind = 2,
    Gather = 3,
    Dungeon = 4,
    Raid = 5,
    Battleground = 6,
    AhErrand = 7,
    Social = 8,
    Rest = 9,
    Explore = 10
};

enum class StancePreset : uint8_t
{
    Balanced = 0,
    Aggressive = 1,
    Cautious = 2,
    Economic = 3,
    Social = 4,
    PvpFocused = 5
};

enum class MemoryAudience : uint8_t
{
    Public = 0,
    Group = 1,
    Guild = 2,
    PrivateWhisper = 3
};

enum class LeaseState : uint8_t
{
    Issued = 0,
    Active = 1,
    Completed = 2,
    Cancelled = 3,
    Expired = 4,
    Indeterminate = 5
};

enum class OutcomeKind : uint8_t
{
    XpGained = 0,
    GoldDelta = 1,
    Death = 2,
    BgWin = 3,
    BgLoss = 4,
    DungeonBossKill = 5,
    DungeonWipe = 6,
    QuestComplete = 7,
    AuctionSold = 8,
    AuctionExpired = 9,
    GatherSuccess = 10,
    Stagnation = 11
};

enum class EventPriority : uint8_t
{
    Background = 0,
    Routine = 1,
    Social = 2,
    Interactive = 3,
    Critical = 4
};

struct DriveVector
{
    float progression = 0.25f;
    float wealth = 0.15f;
    float pvp = 0.15f;
    float pveGroup = 0.20f;
    float socialGuild = 0.10f;
    float chillExplore = 0.15f;
};

struct TacticsProfile
{
    StancePreset stance = StancePreset::Balanced;
    float riskTolerance = 0.50f;
    float aggression = 0.50f;
    float groupingBias = 0.50f;
    float fleeThresholdHpPct = 20.0f;
    int32_t pricingBiasPct = 0; // clamped [-28, +28]
};

struct PersonaProfile
{
    std::string region = "EU";
    int32_t utcOffsetMinutes = 0;
    uint8_t activeStartHour = 17;
    uint8_t activeEndHour = 23;
    uint8_t rpIntensity = 25; // 0..100
    uint8_t chatCadence = 40; // 0..100
    uint8_t helpfulness = 60; // 0..100
    std::string preferredRole = "dps";
    std::string preferredContent = "quest";
    std::string archetype = "adventurer";
};

struct SoulSnapshot
{
    uint64_t botGuid = 0;
    std::string name;
    uint8_t level = 1;
    uint8_t playerClass = 0;
    uint8_t race = 0;
    uint8_t team = 0; // 0 = Alliance, 1 = Horde
    uint32_t zoneId = 0;
    uint32_t mapId = 0;
    uint32_t instanceId = 0;
    uint64_t moneyCopper = 0;
    bool inCombat = false;
    bool inGroup = false;
    bool inRaid = false;
    bool inDungeon = false;
    bool inBattleground = false;
    bool isDead = false;
    bool nearAuctioneer = false;
    bool hasSurplusTradeGoods = false;
    bool xpLocked = false;
    uint32_t minutesSinceProgress = 0;
    DriveVector drives;
    LifeArc lifeArc = LifeArc::Leveler;
    IntentKind currentIntent = IntentKind::Continue;
    TacticsProfile tactics;
    PersonaProfile persona;
};

struct DecisionResult
{
    bool ok = false;
    bool fromFallback = true;
    uint64_t decisionId = 0;
    IntentKind intent = IntentKind::Continue;
    TacticsProfile tactics;
    float confidence = 1.0f;
    std::string reason;
    std::string speech;
    std::string providerTag = "local_drive";
    uint64_t expiresAtMs = 0;
};

struct StrategyDelta
{
    std::vector<std::string> nonCombatAdd;
    std::vector<std::string> nonCombatRemove;
    std::vector<std::string> combatAdd;
    std::vector<std::string> combatRemove;
    std::vector<std::string> deadAdd;
    std::vector<std::string> deadRemove;
    bool empty() const
    {
        return nonCombatAdd.empty() && nonCombatRemove.empty()
            && combatAdd.empty() && combatRemove.empty()
            && deadAdd.empty() && deadRemove.empty();
    }
};

struct MemoryEntry
{
    uint64_t id = 0;
    uint64_t botGuid = 0;
    uint64_t peerGuid = 0; // 0 if world/self observation
    MemoryAudience audience = MemoryAudience::Public;
    std::string speaker;
    std::string content;
    uint8_t importance = 1;
    uint64_t timestampMs = 0;
};

struct ExecutionLease
{
    uint64_t leaseId = 0;
    uint64_t botGuid = 0;
    uint64_t activityId = 0;
    uint64_t targetId = 0;
    uint64_t bootId = 0;
    uint32_t actorGeneration = 0;
    IntentKind intent = IntentKind::Continue;
    std::string adapter;
    uint64_t issuedAtMs = 0;
    uint64_t expiresAtMs = 0;
    LeaseState state = LeaseState::Issued;
    std::string receiptNote;
};

struct InboxEvent
{
    uint64_t eventId = 0;
    uint64_t botGuid = 0;
    uint64_t actorGuid = 0;
    uint64_t coalescingKey = 0;
    EventPriority priority = EventPriority::Routine;
    MemoryAudience audience = MemoryAudience::Public;
    std::string kind;
    std::string payload;
    uint64_t enqueuedAtMs = 0;
};

struct LlmBrainConfig
{
    // Master switches (default off — safe for existing installs)
    bool enabled = false;
    bool aiMmoBridgeEnabled = false;
    RouterMode provider = RouterMode::LocalDrive;

    // External router / OpenAI-compatible settings (loopback only by default)
    std::string sidecarUrl = "http://127.0.0.1:8787";
    std::string baseUrl = "http://127.0.0.1:11434/v1";
    std::string tokenEnvVar = "AIMMO_SIDECAR_TOKEN";
    std::string apiKeyEnvVar = "LLM_BRAIN_API_KEY";
    std::string modelChatter;
    std::string modelDecision;
    bool allowRemoteEndpoints = false;

    // Timing & fail-open bounds
    uint32_t timeoutMs = 450;
    uint32_t maxInFlight = 8;
    uint32_t reservedInteractiveSlots = 2;
    uint32_t maxPayloadBytes = 24576; // 24 KB
    bool failOpenToLocalDrive = true;
    bool strictSchemaRequired = true;
    float minConfidence = 0.70f;

    // Population & chat limits
    uint32_t maxSoulBots = 50;
    bool publicChatEnabled = false;
    bool overnightChatEnabled = false;
    uint32_t globalChatCooldownMs = 22000;
    uint32_t globalChatBurstMs = 5000;
    uint32_t zoneChatCooldownMs = 20000;
    uint32_t botPublicChatCooldownMs = 300000;
    uint32_t botReplyCooldownMs = 40000;
    uint32_t directedSayCooldownMs = 8000;
    uint32_t syntheticEchoTtlMs = 3000;
    uint32_t maxReplyChainDepth = 2;

    // Budget circuit breaker
    double dailyBudgetUsd = 0.00;
    double interactiveReserveFraction = 0.10;
    uint32_t circuitBreakerBaseMs = 30000;
    uint32_t circuitBreakerMaxMs = 900000;

    // Living-world-v3 orchestration knobs
    bool emergentTwinksEnabled = true;
    uint32_t maxActiveBgBots = 60;
    uint32_t maxRaidSize = 20;
    float ahErrandMaxDistYards = 350.0f;
    uint32_t ahShortDurationMinutes = 120;
    uint32_t orphanReaperIntervalMs = 30000;
    uint32_t orphanAliveTimeoutMs = 90000;
    uint32_t orphanDeadTimeoutMs = 180000;
    uint32_t orphanReaperBatchSize = 24;
    uint32_t activityRetentionDays = 30;
    uint32_t decisionIntervalMs = 60000;
};

struct OutcomeEvent
{
    uint64_t botGuid = 0;
    OutcomeKind kind = OutcomeKind::XpGained;
    double magnitude = 0.0;
    uint64_t timestampMs = 0;
    std::string detail;
};

struct AuctionOutcomeEvent
{
    uint32_t itemEntry = 0;
    uint64_t sellerGuid = 0;
    bool sellerIsAhBot = false;
    bool sold = false;
    uint64_t unitPriceCopper = 0;
    uint32_t stackCount = 1;
    uint64_t timestampMs = 0;
};

} // namespace Brain
} // namespace TortoiseBots
