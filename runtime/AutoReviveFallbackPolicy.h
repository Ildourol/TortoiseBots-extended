#pragma once

// Complementary fallback policy alongside runtime/RezHoldPolicy.h (inspired by
// windrunner-wow fe166d6 / 8bebbab, clean-room). Never overrides RezHoldPolicy,
// soulstone/Reincarnation, or an active living rezzer.
//
// When enabled via AiPlayerbot.AutoReviveWithoutRezzer (default 1 / ON), tells
// whether a dead companion in a dungeon/raid may safely auto-revive at the
// master after quiet out-of-combat time:
//  - delaySec (default 30s) when no living Priest/Paladin/Shaman can rez
//  - 2 * delaySec when a living rezzer is present (extra grace period)

#include <cstdint>

namespace TortoiseBots {
namespace AutoReviveFallback {

constexpr std::uint32_t kDefaultDelaySec = 30;
constexpr std::uint32_t kMaxTeleportAttempts = 3;
constexpr float kMasterReviveRangeYd = 10.0f;

struct Inputs
{
    bool enabled = false;
    bool inInstance = false;
    bool masterAliveSameMap = false;
    bool partyInCombat = false;
    bool hasLivingRezzer = false;
    bool hasSelfResurrect = false;
    std::uint32_t quietElapsedSec = 0;
    std::uint32_t delaySec = kDefaultDelaySec;
};

inline std::uint32_t EffectiveDelaySec(Inputs const& in)
{
    std::uint32_t base = in.delaySec ? in.delaySec : kDefaultDelaySec;
    return in.hasLivingRezzer ? base * 2 : base;
}

inline bool ShouldAutoRevive(Inputs const& in)
{
    if (!in.enabled || !in.inInstance || !in.masterAliveSameMap)
        return false;
    if (in.partyInCombat || in.hasSelfResurrect)
        return false;
    return in.quietElapsedSec >= EffectiveDelaySec(in);
}

} // namespace AutoReviveFallback
} // namespace TortoiseBots
