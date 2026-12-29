#pragma once

#include "BrainTypes.h"

#include <string>

namespace TortoiseBots
{
namespace Brain
{

std::string RouterModeToString(RouterMode mode);
RouterMode ParseRouterMode(const std::string& raw, RouterMode fallback = RouterMode::LocalDrive);

std::string IntentKindToString(IntentKind kind);
bool TryParseIntentKind(const std::string& raw, IntentKind& out);

std::string LifeArcToString(LifeArc arc);

std::string StancePresetToString(StancePreset stance);
bool TryParseStancePreset(const std::string& raw, StancePreset& out);

std::string LeaseStateToString(LeaseState state);

bool IsLoopbackUrl(const std::string& url);
bool ValidateEndpointUrl(const std::string& url, bool allowRemote, std::string& outError);

std::string ReadSecretFromEnv(const std::string& envVarName);

void SanitizeAndClampConfig(LlmBrainConfig& cfg);
std::string ValidateConfig(const LlmBrainConfig& cfg);

} // namespace Brain
} // namespace TortoiseBots
