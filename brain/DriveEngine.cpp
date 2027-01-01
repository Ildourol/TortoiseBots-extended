#include "DriveEngine.h"

#include <array>
#include <cmath>

namespace TortoiseBots
{
namespace Brain
{
namespace
{

constexpr float kMinDrive = 0.05f;
constexpr float kMaxDrive = 0.95f;

constexpr float kTwinkEnterPvp = 0.24f;
constexpr float kTwinkGraduatePvp = 0.16f;
constexpr float kTwinkMaxProgressionLead = 0.12f;
constexpr uint32_t kTwinkSoftStagnantMinutes = 240;
constexpr uint32_t kTwinkHardStagnantMinutes = 480;

constexpr uint64_t kIntentBucketMs = 60000ULL;

inline float ClampFloat(float v, float lo, float hi) noexcept
{
    if (!std::isfinite(v))
        return lo;
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

inline double ClampDouble(double v, double lo, double hi) noexcept
{
    if (!std::isfinite(v))
        return lo;
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

constexpr int32_t ClampInt32(int32_t v, int32_t lo, int32_t hi) noexcept
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

constexpr bool IsTwinkBracket(uint8_t level) noexcept
{
    return level == 19 || level == 29 || level == 39 || level == 49;
}

inline uint64_t NextRng(uint64_t& state) noexcept
{
    state = DriveEngine::SplitMix64(state);
    return state;
}

inline float NextUnitFloat(uint64_t& state) noexcept
{
    const uint64_t r = NextRng(state);
    return static_cast<float>(r >> 40) * (1.0f / 16777216.0f);
}

inline uint32_t NextRange(uint64_t& state, uint32_t count) noexcept
{
    if (count == 0)
        return 0;
    return static_cast<uint32_t>(NextRng(state) % count);
}

struct RegionTemplate
{
    const char* name;
    int32_t offsetsMinutes[3];
};

constexpr std::array<RegionTemplate, 4> kRegions = {{
    { "EU",   { 0, 60, 120 } },
    { "NA",   { -300, -360, -480 } },
    { "APAC", { 480, 540, 600 } },
    { "SA",   { -180, -240, -180 } }
}};

constexpr std::array<const char*, 6> kPreferredContents = {
    "quest", "dungeon", "pvp", "gathering", "social", "explore"
};

constexpr std::array<const char*, 7> kArchetypes = {
    "adventurer", "competitor", "merchant", "explorer", "guildmate", "strategist", "crafter"
};

const char* PickPreferredRole(uint8_t playerClass, uint64_t& rng) noexcept
{
    const uint32_t roll = NextRange(rng, 100);
    switch (playerClass)
    {
        case 1: // Warrior
            return (roll < 55) ? "tank" : "dps";
        case 2: // Paladin
            if (roll < 35) return "healer";
            if (roll < 65) return "tank";
            return "dps";
        case 5: // Priest
            return (roll < 70) ? "healer" : "dps";
        case 7: // Shaman
            return (roll < 45) ? "healer" : "dps";
        case 11: // Druid
            if (roll < 35) return "healer";
            if (roll < 65) return "tank";
            return "dps";
        default:
            return "dps";
    }
}

StancePreset InferStanceFromDrives(const DriveVector& d) noexcept
{
    if (d.pvp >= d.progression && d.pvp >= d.wealth && d.pvp >= d.pveGroup && d.pvp >= d.socialGuild && d.pvp >= d.chillExplore)
        return StancePreset::PvpFocused;
    if (d.wealth >= d.progression && d.wealth >= d.pveGroup && d.wealth >= d.socialGuild && d.wealth >= d.chillExplore)
        return StancePreset::Economic;
    if (d.socialGuild >= d.progression && d.socialGuild >= d.pveGroup && d.socialGuild >= d.chillExplore)
        return StancePreset::Social;
    if (d.chillExplore >= d.progression && d.chillExplore >= d.pveGroup)
        return StancePreset::Cautious;
    if (d.progression >= 0.30f)
        return StancePreset::Aggressive;
    return StancePreset::Balanced;
}

} // namespace

uint64_t DriveEngine::SplitMix64(uint64_t x) noexcept
{
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

void DriveEngine::NormalizeDrives(DriveVector& d) noexcept
{
    const auto positiveFinite = [](float v) noexcept -> float {
        return (std::isfinite(v) && v > 0.0f) ? v : 0.0f;
    };

    const float rawSum = positiveFinite(d.progression)
        + positiveFinite(d.wealth)
        + positiveFinite(d.pvp)
        + positiveFinite(d.pveGroup)
        + positiveFinite(d.socialGuild)
        + positiveFinite(d.chillExplore);

    if (!(std::isfinite(rawSum) && rawSum > 0.0f))
    {
        d = DriveVector{};
        return;
    }

    const auto clampDrive = [](float v) noexcept -> float {
        if (!std::isfinite(v) || v < kMinDrive)
            return kMinDrive;
        if (v > kMaxDrive)
            return kMaxDrive;
        return v;
    };

    d.progression = clampDrive(d.progression);
    d.wealth = clampDrive(d.wealth);
    d.pvp = clampDrive(d.pvp);
    d.pveGroup = clampDrive(d.pveGroup);
    d.socialGuild = clampDrive(d.socialGuild);
    d.chillExplore = clampDrive(d.chillExplore);

    const float sum = d.progression + d.wealth + d.pvp + d.pveGroup + d.socialGuild + d.chillExplore;
    if (!(std::isfinite(sum) && sum > 0.0f))
    {
        d = DriveVector{};
        return;
    }

    const float inv = 1.0f / sum;
    d.progression *= inv;
    d.wealth *= inv;
    d.pvp *= inv;
    d.pveGroup *= inv;
    d.socialGuild *= inv;
    d.chillExplore *= inv;
}

DriveVector DriveEngine::InitialDrivesFor(uint64_t botGuid, uint8_t playerClass, uint8_t level) noexcept
{
    uint64_t rng = SplitMix64(botGuid ^ 0xA24BAED4963EE407ULL);

    DriveVector d;
    d.progression = (level >= 60) ? (0.08f + NextUnitFloat(rng) * 0.06f)
                                  : (0.25f + NextUnitFloat(rng) * 0.35f);
    d.wealth = 0.12f + NextUnitFloat(rng) * 0.35f;
    d.pvp = 0.12f + NextUnitFloat(rng) * 0.38f;
    d.pveGroup = 0.14f + NextUnitFloat(rng) * 0.36f;
    d.socialGuild = 0.10f + NextUnitFloat(rng) * 0.28f;
    d.chillExplore = 0.08f + NextUnitFloat(rng) * 0.22f;

    // Subtle classic archetype bias without locking bots into a single playstyle.
    switch (playerClass)
    {
        case 1: // Warrior
        case 2: // Paladin
        case 5: // Priest
        case 11: // Druid
            d.pveGroup += 0.06f;
            break;
        case 3: // Hunter
        case 4: // Rogue
        case 8: // Mage
            d.pvp += 0.06f;
            break;
        case 7: // Shaman
        case 9: // Warlock
            d.pvp += 0.03f;
            d.pveGroup += 0.03f;
            break;
        default:
            break;
    }

    NormalizeDrives(d);
    return d;
}

LifeArc DriveEngine::DeriveLifeArc(const DriveVector& d, uint8_t level, bool xpLocked) noexcept
{
    if (xpLocked && IsTwinkBracket(level))
        return LifeArc::PvpCompetitor;

    const float levelerScore = (level >= 60) ? (d.progression * 0.20f) : d.progression;
    const float wealthScore = d.wealth;
    const float pvpScore = d.pvp;
    const float pveGroupScore = d.pveGroup;
    const float socialScore = d.socialGuild;
    const float exploreScore = d.chillExplore;

    float bestScore = levelerScore;
    LifeArc bestArc = LifeArc::Leveler;

    if (wealthScore > bestScore)
    {
        bestScore = wealthScore;
        bestArc = (wealthScore >= 0.28f) ? LifeArc::MarketTrader : LifeArc::GathererCrafter;
    }
    if (pvpScore > bestScore)
    {
        bestScore = pvpScore;
        bestArc = LifeArc::PvpCompetitor;
    }
    if (pveGroupScore > bestScore)
    {
        bestScore = pveGroupScore;
        bestArc = LifeArc::DungeonDelver;
    }
    if (socialScore > bestScore)
    {
        bestScore = socialScore;
        bestArc = LifeArc::SocialExplorer;
    }
    if (exploreScore > bestScore)
    {
        bestArc = LifeArc::SocialExplorer;
    }

    return bestArc;
}

void DriveEngine::ApplyObservedOutcome(DriveVector& d, const OutcomeEvent& outcome) noexcept
{
    const double mag = std::isfinite(outcome.magnitude) ? outcome.magnitude : 0.0;

    switch (outcome.kind)
    {
        case OutcomeKind::XpGained:
        {
            const float scale = static_cast<float>(ClampDouble(mag / 1000.0, 0.5, 2.5));
            d.progression += 0.015f * scale;
            break;
        }
        case OutcomeKind::GoldDelta:
        {
            if (mag > 0.0)
            {
                const float scale = static_cast<float>(ClampDouble(mag / 5000.0, 0.5, 2.5));
                d.wealth += 0.015f * scale;
            }
            else if (mag < 0.0)
            {
                const float scale = static_cast<float>(ClampDouble(-mag / 10000.0, 0.5, 2.0));
                d.wealth += 0.010f * scale;
            }
            break;
        }
        case OutcomeKind::Death:
            d.pveGroup += 0.020f;
            d.wealth += 0.015f;
            d.progression -= 0.010f;
            break;
        case OutcomeKind::BgWin:
            d.pvp += 0.035f;
            d.socialGuild += 0.008f;
            break;
        case OutcomeKind::BgLoss:
            d.pvp -= 0.010f;
            d.wealth += 0.010f;
            d.progression += 0.008f;
            break;
        case OutcomeKind::DungeonBossKill:
            d.pveGroup += 0.040f;
            d.socialGuild += 0.015f;
            d.progression += 0.010f;
            break;
        case OutcomeKind::DungeonWipe:
            d.pveGroup -= 0.015f;
            d.wealth += 0.015f;
            d.chillExplore += 0.010f;
            break;
        case OutcomeKind::QuestComplete:
            d.progression += 0.030f;
            d.chillExplore += 0.010f;
            d.socialGuild += 0.005f;
            break;
        case OutcomeKind::AuctionSold:
        {
            const float scale = static_cast<float>(ClampDouble(mag / 5000.0, 0.8, 2.0));
            d.wealth += 0.030f * scale;
            break;
        }
        case OutcomeKind::AuctionExpired:
            d.wealth -= 0.012f;
            d.chillExplore += 0.008f;
            break;
        case OutcomeKind::GatherSuccess:
            d.wealth += 0.020f;
            d.chillExplore += 0.015f;
            break;
        case OutcomeKind::Stagnation:
            d.progression -= 0.025f;
            d.pveGroup += 0.015f;
            d.pvp += 0.012f;
            d.wealth += 0.010f;
            d.chillExplore += 0.008f;
            break;
        default:
            break;
    }

    NormalizeDrives(d);
}

void DriveEngine::ObserveCompanionProgress(CompanionProgress& progress, uint64_t botGuid,
                                           uint8_t playerClass, uint8_t level, uint32_t xp,
                                           uint32_t moneyCopper, uint64_t nowMs) noexcept
{
    if (!progress.level || level < progress.level)
    {
        progress.drives = InitialDrivesFor(botGuid, playerClass, level);
        progress.lastProgressAtMs = nowMs;
    }
    else
    {
        if (level > progress.level || xp > progress.xp)
        {
            double const gained = level > progress.level ? 1000.0 : xp - progress.xp;
            ApplyObservedOutcome(progress.drives, {botGuid, OutcomeKind::XpGained, gained, nowMs, {}});
            progress.lastProgressAtMs = nowMs;
        }
        if (moneyCopper != progress.moneyCopper)
        {
            double const change = static_cast<double>(moneyCopper) - progress.moneyCopper;
            ApplyObservedOutcome(progress.drives, {botGuid, OutcomeKind::GoldDelta, change, nowMs, {}});
        }
    }
    progress.level = level;
    progress.xp = xp;
    progress.moneyCopper = moneyCopper;
}

uint8_t DriveEngine::DesiredTwinkBracket(uint8_t level, const DriveVector& d, bool emergentTwinksEnabled) noexcept
{
    if (!emergentTwinksEnabled || level >= 60 || !IsTwinkBracket(level))
        return 0;

    // Require strong PvP leaning to lock at a bracket cap (hysteresis against thrashing).
    if (d.pvp >= 0.28f || (d.pvp >= kTwinkEnterPvp && d.pvp >= d.progression * 0.85f))
        return level;

    return 0;
}

bool DriveEngine::ShouldGraduateTwink(uint8_t level, const DriveVector& d, uint32_t minutesSinceProgress) noexcept
{
    if (level >= 60 || !IsTwinkBracket(level))
        return true;

    if (d.pvp < kTwinkGraduatePvp)
        return true;

    if (d.progression > d.pvp + kTwinkMaxProgressionLead)
        return true;

    if (minutesSinceProgress >= kTwinkHardStagnantMinutes)
        return true;

    if (minutesSinceProgress >= kTwinkSoftStagnantMinutes && d.pvp < 0.30f)
        return true;

    return false;
}

IntentKind DriveEngine::SelectLocalIntent(const SoulSnapshot& snap, uint64_t nowMs) noexcept
{
    if (snap.isDead || snap.inCombat || snap.inDungeon || snap.inBattleground)
        return IntentKind::Continue;

    const DriveVector& d = snap.drives;
    std::array<float, 11> weights{};

    weights[static_cast<size_t>(IntentKind::Continue)] = 0.25f;
    weights[static_cast<size_t>(IntentKind::Quest)] = snap.xpLocked
        ? 0.05f
        : ((snap.level >= 60) ? 0.18f : d.progression * 2.20f);
    weights[static_cast<size_t>(IntentKind::Grind)] = snap.xpLocked
        ? 0.08f
        : (d.progression * 1.15f + ((snap.minutesSinceProgress >= 15) ? 0.20f : 0.0f));
    weights[static_cast<size_t>(IntentKind::Gather)] = d.wealth * 1.35f + d.chillExplore * 0.55f;
    weights[static_cast<size_t>(IntentKind::Dungeon)] = (snap.level >= 15)
        ? (d.pveGroup * 2.00f + (snap.inGroup ? 0.35f : 0.0f))
        : 0.0f;
    weights[static_cast<size_t>(IntentKind::Raid)] = (snap.level >= 60)
        ? (d.pveGroup * 1.80f + (snap.inRaid ? 0.45f : 0.0f))
        : 0.0f;
    weights[static_cast<size_t>(IntentKind::Battleground)] = (snap.level >= 10)
        ? (d.pvp * 2.20f + (snap.xpLocked ? 0.85f : 0.0f))
        : 0.0f;
    weights[static_cast<size_t>(IntentKind::AhErrand)] = (snap.nearAuctioneer && snap.hasSurplusTradeGoods)
        ? (d.wealth * 3.00f + 0.40f)
        : 0.0f;
    weights[static_cast<size_t>(IntentKind::Social)] = d.socialGuild * 1.60f + (snap.inGroup ? 0.20f : 0.0f);
    weights[static_cast<size_t>(IntentKind::Rest)] = d.chillExplore * 0.45f
        + ((snap.minutesSinceProgress >= 45) ? 0.30f : 0.0f);
    weights[static_cast<size_t>(IntentKind::Explore)] = d.chillExplore * 1.45f
        + ((snap.minutesSinceProgress >= 20) ? 0.18f : 0.0f);

    float total = 0.0f;
    for (float& w : weights)
    {
        if (!std::isfinite(w) || w < 0.0f)
            w = 0.0f;
        total += w;
    }

    if (total <= 0.0f)
        return IntentKind::Continue;

    const uint64_t bucket = nowMs / kIntentBucketMs;
    uint64_t rng = SplitMix64(snap.botGuid ^ (bucket * 0x9E3779B97F4A7C15ULL) ^ 0x517CC1B727220A95ULL);
    const float roll = NextUnitFloat(rng) * total;

    float accum = 0.0f;
    for (size_t i = 0; i < weights.size(); ++i)
    {
        accum += weights[i];
        if (roll <= accum && weights[i] > 0.0f)
            return static_cast<IntentKind>(i);
    }

    return IntentKind::Continue;
}

TacticsProfile DriveEngine::DeriveLocalTactics(const DriveVector& d, IntentKind intent) noexcept
{
    TacticsProfile t;

    t.riskTolerance = ClampFloat(0.20f + d.pvp * 0.70f + d.pveGroup * 0.25f - d.chillExplore * 0.25f, 0.05f, 0.95f);
    t.aggression = ClampFloat(0.20f + d.pvp * 0.80f + d.progression * 0.25f - d.socialGuild * 0.20f, 0.05f, 0.95f);
    t.groupingBias = ClampFloat(0.15f + d.pveGroup * 0.75f + d.socialGuild * 0.45f - d.chillExplore * 0.15f, 0.05f, 0.95f);
    t.fleeThresholdHpPct = ClampFloat(32.0f - t.riskTolerance * 22.0f, 8.0f, 38.0f);

    const int32_t rawPricingBias = static_cast<int32_t>(std::lround((d.wealth - 0.18f) * 80.0f));
    t.pricingBiasPct = ClampInt32(rawPricingBias, -28, 28);

    switch (intent)
    {
        case IntentKind::Battleground:
            t.stance = StancePreset::PvpFocused;
            t.aggression += 0.12f;
            t.riskTolerance += 0.10f;
            break;
        case IntentKind::AhErrand:
        case IntentKind::Gather:
            t.stance = StancePreset::Economic;
            t.aggression -= 0.10f;
            t.riskTolerance -= 0.08f;
            break;
        case IntentKind::Social:
        case IntentKind::Rest:
            t.stance = StancePreset::Social;
            t.groupingBias += 0.15f;
            t.aggression -= 0.12f;
            break;
        case IntentKind::Dungeon:
        case IntentKind::Raid:
            t.stance = (d.pveGroup >= 0.28f) ? StancePreset::Balanced : StancePreset::Cautious;
            t.groupingBias += 0.18f;
            break;
        case IntentKind::Grind:
        case IntentKind::Quest:
            if (d.pvp >= 0.28f)
                t.stance = StancePreset::Aggressive;
            else if (d.chillExplore >= 0.24f)
                t.stance = StancePreset::Cautious;
            else
                t.stance = StancePreset::Balanced;
            break;
        case IntentKind::Explore:
            t.stance = StancePreset::Cautious;
            t.riskTolerance -= 0.06f;
            break;
        case IntentKind::Continue:
        default:
            t.stance = InferStanceFromDrives(d);
            break;
    }

    t.riskTolerance = ClampFloat(t.riskTolerance, 0.05f, 0.95f);
    t.aggression = ClampFloat(t.aggression, 0.05f, 0.95f);
    t.groupingBias = ClampFloat(t.groupingBias, 0.05f, 0.95f);
    t.fleeThresholdHpPct = ClampFloat(32.0f - t.riskTolerance * 22.0f, 8.0f, 38.0f);
    t.pricingBiasPct = ClampInt32(t.pricingBiasPct, -28, 28);

    return t;
}

PersonaProfile DriveEngine::BuildSyntheticProfile(uint64_t botGuid, uint8_t playerClass, uint8_t team)
{
    const uint64_t seed = botGuid ^ (static_cast<uint64_t>(team) * 0x9E3779B97F4A7C15ULL) ^ 0xD1B54A32D192ED03ULL;
    uint64_t rng = SplitMix64(seed);

    PersonaProfile p;

    const RegionTemplate& region = kRegions[NextRange(rng, static_cast<uint32_t>(kRegions.size()))];
    p.region = region.name;
    p.utcOffsetMinutes = region.offsetsMinutes[NextRange(rng, 3)];

    // Local evening/late-night start (17..22) for 4..7 hours, converted to UTC with wrap-around.
    const int32_t localStartHour = 17 + static_cast<int32_t>(NextRange(rng, 6));
    const int32_t durationHours = 4 + static_cast<int32_t>(NextRange(rng, 4));
    const int32_t offsetHours = p.utcOffsetMinutes / 60;
    const int32_t utcStart = ((localStartHour - offsetHours) % 24 + 24) % 24;
    const int32_t utcEnd = (utcStart + durationHours) % 24;
    p.activeStartHour = static_cast<uint8_t>(utcStart);
    p.activeEndHour = static_cast<uint8_t>(utcEnd);

    // Skew RP intensity lower so most bots behave like regular players.
    const uint32_t rpRoll = NextRange(rng, 100);
    if (rpRoll < 55)
        p.rpIntensity = static_cast<uint8_t>(NextRange(rng, 21));
    else if (rpRoll < 85)
        p.rpIntensity = static_cast<uint8_t>(21 + NextRange(rng, 35));
    else
        p.rpIntensity = static_cast<uint8_t>(56 + NextRange(rng, 45));

    p.chatCadence = static_cast<uint8_t>(10 + NextRange(rng, 86));
    p.helpfulness = static_cast<uint8_t>(15 + NextRange(rng, 81));
    p.preferredRole = PickPreferredRole(playerClass, rng);
    p.preferredContent = kPreferredContents[NextRange(rng, static_cast<uint32_t>(kPreferredContents.size()))];
    p.archetype = kArchetypes[NextRange(rng, static_cast<uint32_t>(kArchetypes.size()))];

    return p;
}

bool DriveEngine::IsWithinActiveSchedule(const PersonaProfile& persona, uint8_t utcHour) noexcept
{
    const uint8_t hour = static_cast<uint8_t>(utcHour % 24);
    const uint8_t start = static_cast<uint8_t>(persona.activeStartHour % 24);
    const uint8_t end = static_cast<uint8_t>(persona.activeEndHour % 24);

    if (start == end)
        return true;

    if (start < end)
        return hour >= start && hour < end;

    // Wrap-around window (e.g., 20 -> 02).
    return hour >= start || hour < end;
}

} // namespace Brain
} // namespace TortoiseBots
