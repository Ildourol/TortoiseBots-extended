#pragma once

// Complementary supporting policy (inspired by windrunner-wow ff50ecd, clean-room).
// Pure helper deciding when a ground-AoE channel (Blizzard, Rain of Fire,
// Hurricane, Volley) is wasted: either no living attacker remains inside the
// radius or a unit under break-on-damage crowd control would be hit.
//
// Gated behind AiPlayerbot.WastedAoeChannelCancel (default 1 / ON), integrated
// with AvoidAoeStrategy and the existing CancelChannelAction.

#include <cstdint>

namespace TortoiseBots {
namespace WastedAoeChannel {

struct Snapshot
{
    std::uint32_t livingAttackersInArea = 0;
    bool hitsBreakableCc = false;
};

inline bool ShouldCancel(Snapshot const& s)
{
    return s.hitsBreakableCc || s.livingAttackersInArea == 0;
}

} // namespace WastedAoeChannel
} // namespace TortoiseBots
