#pragma once

#include "BrainTypes.h"

#include <string>
#include <vector>

namespace TortoiseBots
{
namespace Brain
{

class StrategyCompiler
{
public:
    static TacticsProfile StancePresetToTactics(StancePreset preset);

    static bool IsAllowedNonCombatStrategy(const std::string& token);
    static bool IsAllowedCombatStrategy(const std::string& token);
    static bool IsProtectedBaselineStrategy(const std::string& token);

    static StrategyDelta CompileIntentToDelta(
        IntentKind intent,
        const TacticsProfile& tactics,
        bool inGroup,
        bool inDungeon);

    static StrategyDelta SanitizeDelta(const StrategyDelta& raw);

    static std::string FormatDeltaString(
        const std::vector<std::string>& add,
        const std::vector<std::string>& remove);

    static bool ParseAndValidateDecisionJson(
        const std::string& jsonText,
        const LlmBrainConfig& cfg,
        DecisionResult& out,
        std::string& outError);
};

} // namespace Brain
} // namespace TortoiseBots
