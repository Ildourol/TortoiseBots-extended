#include "BrainConfig.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace TortoiseBots
{
namespace Brain
{
namespace
{

constexpr uint32_t kMinTimeoutMs = 50;
constexpr uint32_t kMaxTimeoutMs = 10000;
constexpr uint32_t kMinInFlight = 1;
constexpr uint32_t kMaxInFlight = 64;
constexpr uint32_t kMinPayloadBytes = 512;
constexpr uint32_t kMaxPayloadBytes = 1048576;
constexpr float kMinConfidence = 0.0f;
constexpr float kMaxConfidence = 1.0f;
constexpr double kMinInteractiveReserveFraction = 0.0;
constexpr double kMaxInteractiveReserveFraction = 0.9;
constexpr uint32_t kMaxActiveBgBots = 500;
constexpr uint32_t kMinRaidSize = 5;
constexpr uint32_t kMaxRaidSize = 40;
constexpr float kMinAhErrandDistYards = 10.0f;
constexpr float kMaxAhErrandDistYards = 2000.0f;
constexpr uint32_t kMinOrphanReaperBatchSize = 1;
constexpr uint32_t kMaxOrphanReaperBatchSize = 200;
constexpr uint32_t kMinDecisionIntervalMs = 5000;
constexpr uint32_t kMaxDecisionIntervalMs = 3600000;
constexpr uint32_t kMaxReplyChainDepth = 5;
constexpr uint32_t kMinCircuitBreakerBaseMs = 1000;
constexpr uint32_t kMaxCircuitBreakerBaseMs = 3600000;
constexpr uint32_t kMaxCircuitBreakerMaxMs = 86400000;

std::string ToLowerAscii(const std::string& input)
{
    std::string out;
    out.reserve(input.size());
    for (char ch : input)
    {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return out;
}

std::string NormalizeEnumToken(const std::string& raw)
{
    size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start])))
    {
        ++start;
    }

    size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1])))
    {
        --end;
    }

    std::string out;
    out.reserve(end - start);
    for (size_t i = start; i < end; ++i)
    {
        const unsigned char ch = static_cast<unsigned char>(raw[i]);
        if (ch == '-' || ch == ' ')
        {
            out.push_back('_');
        }
        else
        {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return out;
}

bool IsValidEnvVarName(const std::string& name)
{
    if (name.empty())
    {
        return false;
    }

    for (char ch : name)
    {
        const unsigned char u = static_cast<unsigned char>(ch);
        if (!((u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9') || u == '_'))
        {
            return false;
        }
    }
    return true;
}

bool IsValidPortString(const std::string& port)
{
    if (port.empty() || port.size() > 5)
    {
        return false;
    }

    uint32_t value = 0;
    for (char ch : port)
    {
        if (ch < '0' || ch > '9')
        {
            return false;
        }
        value = value * 10u + static_cast<uint32_t>(ch - '0');
    }
    return value >= 1u && value <= 65535u;
}

bool IsIpv4Loopback(const std::string& host)
{
    uint32_t octets[4] = {0, 0, 0, 0};
    size_t octetIndex = 0;
    size_t pos = 0;

    while (pos <= host.size())
    {
        if (octetIndex >= 4)
        {
            return false;
        }

        const size_t dot = host.find('.', pos);
        const size_t end = (dot == std::string::npos) ? host.size() : dot;
        const size_t len = end - pos;
        if (len == 0 || len > 3)
        {
            return false;
        }

        uint32_t value = 0;
        for (size_t i = pos; i < end; ++i)
        {
            const char ch = host[i];
            if (ch < '0' || ch > '9')
            {
                return false;
            }
            value = value * 10u + static_cast<uint32_t>(ch - '0');
        }
        if (value > 255u)
        {
            return false;
        }

        octets[octetIndex++] = value;
        if (dot == std::string::npos)
        {
            break;
        }
        pos = dot + 1;
    }

    return octetIndex == 4 && octets[0] == 127u;
}

bool IsLoopbackHost(const std::string& lowerHost)
{
    return lowerHost == "localhost"
        || lowerHost == "::1"
        || lowerHost == "0:0:0:0:0:0:0:1"
        || IsIpv4Loopback(lowerHost);
}

struct ParsedHttpUrl
{
    std::string scheme;
    std::string host; // lowercased, IPv6 brackets stripped
};

bool ParseHttpUrl(const std::string& url, ParsedHttpUrl& out, std::string& outError)
{
    if (url.empty())
    {
        outError = "Endpoint URL is empty.";
        return false;
    }

    for (char ch : url)
    {
        const unsigned char u = static_cast<unsigned char>(ch);
        if (u <= 0x20 || u == 0x7F)
        {
            outError = "Endpoint URL must not contain whitespace or control characters.";
            return false;
        }
    }

    const size_t schemeEnd = url.find("://");
    if (schemeEnd == std::string::npos)
    {
        outError = "Endpoint URL must include an http:// or https:// scheme.";
        return false;
    }

    const std::string scheme = ToLowerAscii(url.substr(0, schemeEnd));
    if (scheme != "http" && scheme != "https")
    {
        outError = "Endpoint URL scheme must be http or https.";
        return false;
    }

    const size_t authorityStart = schemeEnd + 3;
    const size_t authorityEnd = url.find_first_of("/?#", authorityStart);
    const std::string authority = (authorityEnd == std::string::npos)
        ? url.substr(authorityStart)
        : url.substr(authorityStart, authorityEnd - authorityStart);

    if (authority.empty())
    {
        outError = "Endpoint URL is missing a host.";
        return false;
    }

    if (authority.find('@') != std::string::npos)
    {
        outError = "Endpoint URL must not contain embedded credentials or '@'.";
        return false;
    }

    if (authority.find('\\') != std::string::npos)
    {
        outError = "Endpoint URL must not contain backslashes in the authority.";
        return false;
    }

    std::string host;
    if (authority.front() == '[')
    {
        const size_t closeBracket = authority.find(']');
        if (closeBracket == std::string::npos)
        {
            outError = "Endpoint URL contains an unterminated IPv6 literal.";
            return false;
        }

        host = ToLowerAscii(authority.substr(1, closeBracket - 1));
        if (host.empty())
        {
            outError = "Endpoint URL contains an empty IPv6 literal.";
            return false;
        }

        if (closeBracket + 1 < authority.size())
        {
            if (authority[closeBracket + 1] != ':')
            {
                outError = "Endpoint URL has unexpected characters after IPv6 literal.";
                return false;
            }
            const std::string port = authority.substr(closeBracket + 2);
            if (!IsValidPortString(port))
            {
                outError = "Endpoint URL contains an invalid port number.";
                return false;
            }
        }
    }
    else
    {
        const size_t colon = authority.find(':');
        if (colon != std::string::npos)
        {
            if (authority.find(':', colon + 1) != std::string::npos)
            {
                outError = "Endpoint URL IPv6 hosts must be enclosed in brackets.";
                return false;
            }
            host = ToLowerAscii(authority.substr(0, colon));
            const std::string port = authority.substr(colon + 1);
            if (!IsValidPortString(port))
            {
                outError = "Endpoint URL contains an invalid port number.";
                return false;
            }
        }
        else
        {
            host = ToLowerAscii(authority);
        }

        if (host.empty())
        {
            outError = "Endpoint URL is missing a host.";
            return false;
        }
    }

    out.scheme = scheme;
    out.host = host;
    outError.clear();
    return true;
}

template <typename T>
T ClampValue(T value, T minVal, T maxVal)
{
    return (std::max)(minVal, (std::min)(value, maxVal));
}

} // namespace

std::string RouterModeToString(RouterMode mode)
{
    switch (mode)
    {
        case RouterMode::LocalDrive:     return "local_drive";
        case RouterMode::OpenAiCompat:   return "openai_compat";
        case RouterMode::ExternalRouter: return "external_router";
    }
    return "local_drive";
}

RouterMode ParseRouterMode(const std::string& raw, RouterMode fallback)
{
    const std::string normalized = NormalizeEnumToken(raw);
    if (normalized == "local_drive" || normalized == "localdrive" || normalized == "local" || normalized == "none" || normalized == "off")
    {
        return RouterMode::LocalDrive;
    }
    if (normalized == "openai_compat" || normalized == "openaicompat" || normalized == "openai" || normalized == "openai_compatible")
    {
        return RouterMode::OpenAiCompat;
    }
    if (normalized == "external_router" || normalized == "externalrouter" || normalized == "external" || normalized == "sidecar" || normalized == "aimmo")
    {
        return RouterMode::ExternalRouter;
    }
    return fallback;
}

std::string IntentKindToString(IntentKind kind)
{
    switch (kind)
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

bool TryParseIntentKind(const std::string& raw, IntentKind& out)
{
    const std::string normalized = NormalizeEnumToken(raw);
    if (normalized == "continue")
    {
        out = IntentKind::Continue;
        return true;
    }
    if (normalized == "quest")
    {
        out = IntentKind::Quest;
        return true;
    }
    if (normalized == "grind")
    {
        out = IntentKind::Grind;
        return true;
    }
    if (normalized == "gather")
    {
        out = IntentKind::Gather;
        return true;
    }
    if (normalized == "dungeon")
    {
        out = IntentKind::Dungeon;
        return true;
    }
    if (normalized == "raid")
    {
        out = IntentKind::Raid;
        return true;
    }
    if (normalized == "battleground" || normalized == "bg")
    {
        out = IntentKind::Battleground;
        return true;
    }
    if (normalized == "ah_errand" || normalized == "aherrand" || normalized == "auction")
    {
        out = IntentKind::AhErrand;
        return true;
    }
    if (normalized == "social")
    {
        out = IntentKind::Social;
        return true;
    }
    if (normalized == "rest")
    {
        out = IntentKind::Rest;
        return true;
    }
    if (normalized == "explore")
    {
        out = IntentKind::Explore;
        return true;
    }
    return false;
}

std::string LifeArcToString(LifeArc arc)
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

std::string StancePresetToString(StancePreset stance)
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

bool TryParseStancePreset(const std::string& raw, StancePreset& out)
{
    const std::string normalized = NormalizeEnumToken(raw);
    if (normalized == "balanced")
    {
        out = StancePreset::Balanced;
        return true;
    }
    if (normalized == "aggressive")
    {
        out = StancePreset::Aggressive;
        return true;
    }
    if (normalized == "cautious")
    {
        out = StancePreset::Cautious;
        return true;
    }
    if (normalized == "economic")
    {
        out = StancePreset::Economic;
        return true;
    }
    if (normalized == "social")
    {
        out = StancePreset::Social;
        return true;
    }
    if (normalized == "pvp_focused" || normalized == "pvpfocused" || normalized == "pvp")
    {
        out = StancePreset::PvpFocused;
        return true;
    }
    return false;
}

std::string LeaseStateToString(LeaseState state)
{
    switch (state)
    {
        case LeaseState::Issued:        return "issued";
        case LeaseState::Active:        return "active";
        case LeaseState::Completed:     return "completed";
        case LeaseState::Cancelled:     return "cancelled";
        case LeaseState::Expired:       return "expired";
        case LeaseState::Indeterminate: return "indeterminate";
    }
    return "issued";
}

bool IsLoopbackUrl(const std::string& url)
{
    ParsedHttpUrl parsed;
    std::string error;
    if (!ParseHttpUrl(url, parsed, error))
    {
        return false;
    }
    return IsLoopbackHost(parsed.host);
}

bool ValidateEndpointUrl(const std::string& url, bool allowRemote, std::string& outError)
{
    ParsedHttpUrl parsed;
    if (!ParseHttpUrl(url, parsed, outError))
    {
        return false;
    }

    if (!allowRemote && !IsLoopbackHost(parsed.host))
    {
        outError = "Endpoint URL must use a loopback host (127.0.0.1, localhost, or [::1]) when allowRemoteEndpoints is false.";
        return false;
    }

    outError.clear();
    return true;
}

std::string ReadSecretFromEnv(const std::string& envVarName)
{
    if (!IsValidEnvVarName(envVarName))
    {
        return {};
    }

#ifdef _MSC_VER
    char* raw = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&raw, &len, envVarName.c_str()) != 0 || raw == nullptr)
    {
        return {};
    }
    std::string value(raw);
    std::free(raw);
    return value;
#else
    const char* raw = std::getenv(envVarName.c_str());
    return raw != nullptr ? std::string(raw) : std::string{};
#endif
}

void SanitizeAndClampConfig(LlmBrainConfig& cfg)
{
    cfg.timeoutMs = ClampValue(cfg.timeoutMs, kMinTimeoutMs, kMaxTimeoutMs);
    cfg.maxInFlight = ClampValue(cfg.maxInFlight, kMinInFlight, kMaxInFlight);
    if (cfg.reservedInteractiveSlots >= cfg.maxInFlight)
    {
        cfg.reservedInteractiveSlots = cfg.maxInFlight - 1u;
    }

    cfg.maxPayloadBytes = ClampValue(cfg.maxPayloadBytes, kMinPayloadBytes, kMaxPayloadBytes);

    if (!std::isfinite(cfg.minConfidence))
    {
        cfg.minConfidence = 0.70f;
    }
    else
    {
        cfg.minConfidence = ClampValue(cfg.minConfidence, kMinConfidence, kMaxConfidence);
    }

    if (!std::isfinite(cfg.interactiveReserveFraction))
    {
        cfg.interactiveReserveFraction = 0.10;
    }
    else
    {
        cfg.interactiveReserveFraction = ClampValue(
            cfg.interactiveReserveFraction,
            kMinInteractiveReserveFraction,
            kMaxInteractiveReserveFraction);
    }

    if (!std::isfinite(cfg.dailyBudgetUsd) || cfg.dailyBudgetUsd < 0.0)
    {
        cfg.dailyBudgetUsd = 0.0;
    }

    cfg.maxActiveBgBots = ClampValue(cfg.maxActiveBgBots, 0u, kMaxActiveBgBots);
    cfg.maxRaidSize = ClampValue(cfg.maxRaidSize, kMinRaidSize, kMaxRaidSize);

    if (!std::isfinite(cfg.ahErrandMaxDistYards))
    {
        cfg.ahErrandMaxDistYards = 350.0f;
    }
    else
    {
        cfg.ahErrandMaxDistYards = ClampValue(cfg.ahErrandMaxDistYards, kMinAhErrandDistYards, kMaxAhErrandDistYards);
    }

    cfg.orphanReaperBatchSize = ClampValue(cfg.orphanReaperBatchSize, kMinOrphanReaperBatchSize, kMaxOrphanReaperBatchSize);
    cfg.decisionIntervalMs = ClampValue(cfg.decisionIntervalMs, kMinDecisionIntervalMs, kMaxDecisionIntervalMs);
    cfg.maxReplyChainDepth = ClampValue(cfg.maxReplyChainDepth, 0u, kMaxReplyChainDepth);

    cfg.circuitBreakerBaseMs = ClampValue(cfg.circuitBreakerBaseMs, kMinCircuitBreakerBaseMs, kMaxCircuitBreakerBaseMs);
    cfg.circuitBreakerMaxMs = ClampValue(cfg.circuitBreakerMaxMs, cfg.circuitBreakerBaseMs, kMaxCircuitBreakerMaxMs);

    if (cfg.provider == RouterMode::ExternalRouter)
    {
        std::string urlError;
        if (!ValidateEndpointUrl(cfg.sidecarUrl, cfg.allowRemoteEndpoints, urlError))
        {
            cfg.provider = RouterMode::LocalDrive;
        }
    }
    else if (cfg.provider == RouterMode::OpenAiCompat)
    {
        std::string urlError;
        if (!ValidateEndpointUrl(cfg.baseUrl, cfg.allowRemoteEndpoints, urlError))
        {
            cfg.provider = RouterMode::LocalDrive;
        }
    }
}

std::string ValidateConfig(const LlmBrainConfig& cfg)
{
    if (cfg.timeoutMs < kMinTimeoutMs || cfg.timeoutMs > kMaxTimeoutMs)
    {
        return "timeoutMs must be in range [50, 10000].";
    }
    if (cfg.maxInFlight < kMinInFlight || cfg.maxInFlight > kMaxInFlight)
    {
        return "maxInFlight must be in range [1, 64].";
    }
    if (cfg.reservedInteractiveSlots >= cfg.maxInFlight)
    {
        return "reservedInteractiveSlots must be strictly less than maxInFlight.";
    }
    if (cfg.maxPayloadBytes < kMinPayloadBytes || cfg.maxPayloadBytes > kMaxPayloadBytes)
    {
        return "maxPayloadBytes must be in range [512, 1048576].";
    }
    if (!std::isfinite(cfg.minConfidence) || cfg.minConfidence < kMinConfidence || cfg.minConfidence > kMaxConfidence)
    {
        return "minConfidence must be a finite number in range [0.0, 1.0].";
    }
    if (!std::isfinite(cfg.interactiveReserveFraction)
        || cfg.interactiveReserveFraction < kMinInteractiveReserveFraction
        || cfg.interactiveReserveFraction > kMaxInteractiveReserveFraction)
    {
        return "interactiveReserveFraction must be a finite number in range [0.0, 0.9].";
    }
    if (!std::isfinite(cfg.dailyBudgetUsd) || cfg.dailyBudgetUsd < 0.0)
    {
        return "dailyBudgetUsd must be a finite number >= 0.0.";
    }
    if (cfg.maxActiveBgBots > kMaxActiveBgBots)
    {
        return "maxActiveBgBots must be in range [0, 500].";
    }
    if (cfg.maxRaidSize < kMinRaidSize || cfg.maxRaidSize > kMaxRaidSize)
    {
        return "maxRaidSize must be in range [5, 40].";
    }
    if (!std::isfinite(cfg.ahErrandMaxDistYards)
        || cfg.ahErrandMaxDistYards < kMinAhErrandDistYards
        || cfg.ahErrandMaxDistYards > kMaxAhErrandDistYards)
    {
        return "ahErrandMaxDistYards must be a finite number in range [10, 2000].";
    }
    if (cfg.orphanReaperBatchSize < kMinOrphanReaperBatchSize || cfg.orphanReaperBatchSize > kMaxOrphanReaperBatchSize)
    {
        return "orphanReaperBatchSize must be in range [1, 200].";
    }
    if (cfg.decisionIntervalMs < kMinDecisionIntervalMs || cfg.decisionIntervalMs > kMaxDecisionIntervalMs)
    {
        return "decisionIntervalMs must be in range [5000, 3600000].";
    }
    if (cfg.maxReplyChainDepth > kMaxReplyChainDepth)
    {
        return "maxReplyChainDepth must be in range [0, 5].";
    }
    if (cfg.circuitBreakerBaseMs < kMinCircuitBreakerBaseMs || cfg.circuitBreakerBaseMs > kMaxCircuitBreakerBaseMs)
    {
        return "circuitBreakerBaseMs must be in range [1000, 3600000].";
    }
    if (cfg.circuitBreakerMaxMs < cfg.circuitBreakerBaseMs || cfg.circuitBreakerMaxMs > kMaxCircuitBreakerMaxMs)
    {
        return "circuitBreakerMaxMs must be in range [circuitBreakerBaseMs, 86400000].";
    }
    if (!cfg.tokenEnvVar.empty() && !IsValidEnvVarName(cfg.tokenEnvVar))
    {
        return "tokenEnvVar must contain only ASCII letters, digits, and underscores.";
    }
    if (!cfg.apiKeyEnvVar.empty() && !IsValidEnvVarName(cfg.apiKeyEnvVar))
    {
        return "apiKeyEnvVar must contain only ASCII letters, digits, and underscores.";
    }

    std::string urlError;
    if (cfg.provider == RouterMode::ExternalRouter)
    {
        if (!ValidateEndpointUrl(cfg.sidecarUrl, cfg.allowRemoteEndpoints, urlError))
        {
            return "Invalid sidecarUrl: " + urlError;
        }
    }
    else if (cfg.provider == RouterMode::OpenAiCompat)
    {
        if (!ValidateEndpointUrl(cfg.baseUrl, cfg.allowRemoteEndpoints, urlError))
        {
            return "Invalid baseUrl: " + urlError;
        }
    }

    return {};
}

} // namespace Brain
} // namespace TortoiseBots
