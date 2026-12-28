#pragma once

// Hired companions loot by default. AiPlayerbot.HireLoot = 0 keeps a hire off
// every corpse, makes it pass on every roll and gives up its loot turn at the
// kill (host/BotPlayerAdapter.cpp). Pool bots and owned alts are untouched.
// Header-only; exercised standalone in tools/test_hire_loot_policy.cpp.

namespace TortoiseBots
{
inline bool HireMayLoot(bool isHired, bool hireLoot)
{
    return !isHired || hireLoot;
}

} // namespace TortoiseBots
