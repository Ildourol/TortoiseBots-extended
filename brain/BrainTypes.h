#pragma once

#include <cstdint>
#include <string>

namespace TortoiseBots
{
namespace Brain
{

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

struct OutcomeEvent
{
    uint64_t botGuid = 0;
    OutcomeKind kind = OutcomeKind::XpGained;
    double magnitude = 0.0;
    uint64_t timestampMs = 0;
    std::string detail;
};

} // namespace Brain
} // namespace TortoiseBots
