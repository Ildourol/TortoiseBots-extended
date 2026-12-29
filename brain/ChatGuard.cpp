#include "ChatGuard.h"

#include <algorithm>
#include <cctype>
#include <limits>

namespace TortoiseBots
{
namespace Brain
{
namespace
{

constexpr uint64_t kFnv1aOffsetBasis = 14695981039346656037ULL;
constexpr uint64_t kFnv1aPrime = 1099511628211ULL;
constexpr size_t kAutoPruneThreshold = 4096;

char AsciiToLower(unsigned char ch)
{
    if (ch >= 'A' && ch <= 'Z')
        return static_cast<char>(ch + ('a' - 'A'));
    return static_cast<char>(ch);
}

bool IsUtf8ContinuationByte(unsigned char ch)
{
    return (ch & 0xC0u) == 0x80u;
}

size_t Utf8SafeTruncateLength(const std::string& text, size_t maxLen)
{
    if (text.size() <= maxLen)
        return text.size();

    size_t cut = maxLen;
    while (cut > 0 && IsUtf8ContinuationByte(static_cast<unsigned char>(text[cut])))
        --cut;

    if (cut == 0)
        return 0;

    const unsigned char lead = static_cast<unsigned char>(text[cut]);
    size_t seqLen = 1;
    if ((lead & 0xE0u) == 0xC0u)
        seqLen = 2;
    else if ((lead & 0xF0u) == 0xE0u)
        seqLen = 3;
    else if ((lead & 0xF8u) == 0xF0u)
        seqLen = 4;

    if (cut + seqLen <= maxLen)
        return cut + seqLen;

    return cut;
}

bool IsKnownReadyCheckTag(const std::string& lowerTag)
{
    return lowerTag == "hp"
        || lowerTag == "mp"
        || lowerTag == "food"
        || lowerTag == "water"
        || lowerTag == "bandage"
        || lowerTag == "pot"
        || lowerTag == "potion"
        || lowerTag == "ammo"
        || lowerTag == "arrow"
        || lowerTag == "bullet"
        || lowerTag == "reagent"
        || lowerTag == "shard"
        || lowerTag == "flask"
        || lowerTag == "elixir"
        || lowerTag == "scroll"
        || lowerTag == "buff";
}

} // namespace

ChatGuard::ChatGuard(const LlmBrainConfig& cfg)
    : cfg_(cfg)
{
}

void ChatGuard::Configure(const LlmBrainConfig& cfg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    cfg_ = cfg;
}

uint64_t ChatGuard::HashTextFnv1a(const std::string& normalized)
{
    uint64_t hash = kFnv1aOffsetBasis;
    for (unsigned char ch : normalized)
    {
        hash ^= static_cast<uint64_t>(ch);
        hash *= kFnv1aPrime;
    }
    return hash;
}

std::string ChatGuard::NormalizeAndFoldClientText(const std::string& input, size_t maxLen)
{
    if (maxLen == 0 || input.empty())
        return {};

    std::string out;
    out.reserve((std::min)(input.size(), maxLen));

    bool lastWasSpace = true; // trims leading spaces automatically
    for (unsigned char ch : input)
    {
        if (ch < 0x20u || ch == 0x7Fu)
        {
            if (ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f')
            {
                if (!lastWasSpace)
                {
                    out.push_back(' ');
                    lastWasSpace = true;
                }
            }
            continue;
        }

        if (ch == ' ')
        {
            if (!lastWasSpace)
            {
                out.push_back(' ');
                lastWasSpace = true;
            }
            continue;
        }

        out.push_back(static_cast<char>(ch));
        lastWasSpace = false;
    }

    while (!out.empty() && out.back() == ' ')
        out.pop_back();

    if (out.size() > maxLen)
    {
        const size_t safeLen = Utf8SafeTruncateLength(out, maxLen);
        out.resize(safeLen);
        while (!out.empty() && out.back() == ' ')
            out.pop_back();
    }

    return out;
}

bool ChatGuard::IsNativeReadyCheckNoise(const std::string& message)
{
    if (message.empty())
        return false;

    size_t taggedCount = 0;
    size_t pos = 0;
    const size_t len = message.size();

    while (pos < len)
    {
        const size_t open = message.find('[', pos);
        if (open == std::string::npos)
            break;

        const size_t close = message.find(']', open + 1);
        if (close == std::string::npos)
            break;

        pos = close + 1;

        if (close <= open + 1)
            continue;

        std::string lowerTag;
        lowerTag.reserve(close - open - 1);
        bool validTag = true;
        for (size_t i = open + 1; i < close; ++i)
        {
            const unsigned char c = static_cast<unsigned char>(message[i]);
            if (std::isalpha(c) || c == ' ')
            {
                lowerTag.push_back(AsciiToLower(c));
            }
            else
            {
                validTag = false;
                break;
            }
        }

        if (!validTag)
            continue;

        size_t cursor = close + 1;
        while (cursor < len && message[cursor] == ' ')
            ++cursor;

        if (cursor >= len || (message[cursor] != 'x' && message[cursor] != 'X'))
            continue;

        ++cursor;
        if (cursor >= len || !std::isdigit(static_cast<unsigned char>(message[cursor])))
            continue;

        while (cursor < len && std::isdigit(static_cast<unsigned char>(message[cursor])))
            ++cursor;

        pos = cursor;

        if (IsKnownReadyCheckTag(lowerTag))
            return true;

        ++taggedCount;
        if (taggedCount >= 2)
            return true;
    }

    return false;
}

uint64_t ChatGuard::HashNormalizedCaseInsensitive(const std::string& message)
{
    std::string normalized = NormalizeAndFoldClientText(message);
    for (char& ch : normalized)
        ch = AsciiToLower(static_cast<unsigned char>(ch));
    return HashTextFnv1a(normalized);
}

bool ChatGuard::IsWithinCooldown(uint64_t lastMs, uint64_t cooldownMs, uint64_t nowMs)
{
    if (cooldownMs == 0)
        return false;
    if (nowMs < lastMs)
        return false;
    return (nowMs - lastMs) < cooldownMs;
}

uint64_t ChatGuard::DuplicateWindowMsLocked() const
{
    return (std::max)(static_cast<uint64_t>(cfg_.zoneChatCooldownMs),
                      (std::max)(static_cast<uint64_t>(cfg_.globalChatCooldownMs),
                                 static_cast<uint64_t>(cfg_.botPublicChatCooldownMs)));
}

void ChatGuard::MarkSyntheticSay(uint64_t botGuid, const std::string& message, uint64_t nowMs)
{
    const uint64_t msgHash = HashNormalizedCaseInsensitive(message);
    std::lock_guard<std::mutex> lock(mutex_);

    if (syntheticSays_.size() >= kAutoPruneThreshold)
        PruneExpiredLocked(nowMs);

    const uint64_t maxU64 = std::numeric_limits<uint64_t>::max();
    const uint64_t ttl = cfg_.syntheticEchoTtlMs;
    const uint64_t expiresAtMs = (maxU64 - nowMs < ttl) ? maxU64 : (nowMs + ttl);
    syntheticSays_[PairKey{botGuid, msgHash}] = expiresAtMs;
}

bool ChatGuard::ConsumeSyntheticSay(uint64_t botGuid, const std::string& message, uint64_t nowMs)
{
    const uint64_t msgHash = HashNormalizedCaseInsensitive(message);
    std::lock_guard<std::mutex> lock(mutex_);

    const auto it = syntheticSays_.find(PairKey{botGuid, msgHash});
    if (it == syntheticSays_.end())
        return false;

    const bool alive = (nowMs <= it->second);
    syntheticSays_.erase(it);
    return alive;
}

bool ChatGuard::CanEmitPublicChat(
    uint64_t botGuid,
    uint32_t zoneId,
    const std::string& message,
    uint32_t humansOnline,
    uint64_t nowMs,
    std::string& outRejectReason) const
{
    outRejectReason.clear();

    const std::string normalized = NormalizeAndFoldClientText(message);
    if (normalized.empty())
    {
        outRejectReason = "empty_message";
        return false;
    }

    std::string folded = normalized;
    for (char& ch : folded)
        ch = AsciiToLower(static_cast<unsigned char>(ch));
    const uint64_t msgHash = HashTextFnv1a(folded);

    std::lock_guard<std::mutex> lock(mutex_);

    if (!cfg_.publicChatEnabled)
    {
        outRejectReason = "public_chat_disabled";
        return false;
    }

    if (humansOnline == 0 && !cfg_.overnightChatEnabled)
    {
        outRejectReason = "overnight_no_humans";
        return false;
    }

    if (hasGlobalPublic_)
    {
        if (IsWithinCooldown(lastGlobalPublicMs_, cfg_.globalChatBurstMs, nowMs))
        {
            outRejectReason = "global_burst_cooldown";
            return false;
        }
        if (IsWithinCooldown(lastGlobalPublicMs_, cfg_.globalChatCooldownMs, nowMs))
        {
            outRejectReason = "global_cooldown";
            return false;
        }
    }

    const auto zoneIt = zoneLastPublicMs_.find(zoneId);
    if (zoneIt != zoneLastPublicMs_.end() && IsWithinCooldown(zoneIt->second, cfg_.zoneChatCooldownMs, nowMs))
    {
        outRejectReason = "zone_cooldown";
        return false;
    }

    const auto botIt = botLastPublicMs_.find(botGuid);
    if (botIt != botLastPublicMs_.end() && IsWithinCooldown(botIt->second, cfg_.botPublicChatCooldownMs, nowMs))
    {
        outRejectReason = "bot_public_cooldown";
        return false;
    }

    const auto hashIt = recentPublicHashes_.find(msgHash);
    if (hashIt != recentPublicHashes_.end() && nowMs < hashIt->second)
    {
        outRejectReason = "duplicate_message";
        return false;
    }

    return true;
}

void ChatGuard::RecordPublicChatEmitted(
    uint64_t botGuid,
    uint32_t zoneId,
    const std::string& message,
    uint64_t nowMs)
{
    const uint64_t msgHash = HashNormalizedCaseInsensitive(message);
    std::lock_guard<std::mutex> lock(mutex_);

    if (botLastPublicMs_.size() >= kAutoPruneThreshold || recentPublicHashes_.size() >= kAutoPruneThreshold)
        PruneExpiredLocked(nowMs);

    hasGlobalPublic_ = true;
    lastGlobalPublicMs_ = nowMs;
    zoneLastPublicMs_[zoneId] = nowMs;
    botLastPublicMs_[botGuid] = nowMs;

    const uint64_t dupWindowMs = DuplicateWindowMsLocked();
    if (dupWindowMs > 0)
    {
        const uint64_t maxU64 = std::numeric_limits<uint64_t>::max();
        const uint64_t expiresAtMs = (maxU64 - nowMs < dupWindowMs) ? maxU64 : (nowMs + dupWindowMs);
        recentPublicHashes_[msgHash] = expiresAtMs;
    }
}

bool ChatGuard::CanReplyToPlayer(
    uint64_t botGuid,
    uint64_t speakerGuid,
    bool isWhisper,
    bool isBotSpeaker,
    uint32_t chainDepth,
    uint64_t nowMs,
    std::string& outRejectReason) const
{
    outRejectReason.clear();

    std::lock_guard<std::mutex> lock(mutex_);

    if (isBotSpeaker && chainDepth >= cfg_.maxReplyChainDepth)
    {
        outRejectReason = "reply_chain_depth_exceeded";
        return false;
    }

    if (!isWhisper)
    {
        if (!isBotSpeaker)
        {
            const auto pairIt = lastDirectedReplyByPair_.find(PairKey{botGuid, speakerGuid});
            if (pairIt != lastDirectedReplyByPair_.end()
                && IsWithinCooldown(pairIt->second, cfg_.directedSayCooldownMs, nowMs))
            {
                outRejectReason = "directed_say_cooldown";
                return false;
            }
        }
        else
        {
            const auto botIt = lastNonWhisperReplyByBot_.find(botGuid);
            if (botIt != lastNonWhisperReplyByBot_.end()
                && IsWithinCooldown(botIt->second, cfg_.botReplyCooldownMs, nowMs))
            {
                outRejectReason = "bot_reply_cooldown";
                return false;
            }
        }
    }

    return true;
}

void ChatGuard::RecordReplyEmitted(
    uint64_t botGuid,
    uint64_t speakerGuid,
    bool isWhisper,
    uint64_t nowMs)
{
    if (isWhisper)
        return;

    std::lock_guard<std::mutex> lock(mutex_);

    if (lastNonWhisperReplyByBot_.size() >= kAutoPruneThreshold
        || lastDirectedReplyByPair_.size() >= kAutoPruneThreshold)
    {
        PruneExpiredLocked(nowMs);
    }

    lastNonWhisperReplyByBot_[botGuid] = nowMs;
    lastDirectedReplyByPair_[PairKey{botGuid, speakerGuid}] = nowMs;
}

void ChatGuard::PruneExpired(uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    PruneExpiredLocked(nowMs);
}

void ChatGuard::PruneExpiredLocked(uint64_t nowMs)
{
    for (auto it = syntheticSays_.begin(); it != syntheticSays_.end();)
    {
        if (nowMs > it->second)
            it = syntheticSays_.erase(it);
        else
            ++it;
    }

    for (auto it = recentPublicHashes_.begin(); it != recentPublicHashes_.end();)
    {
        if (nowMs >= it->second)
            it = recentPublicHashes_.erase(it);
        else
            ++it;
    }

    for (auto it = zoneLastPublicMs_.begin(); it != zoneLastPublicMs_.end();)
    {
        if (!IsWithinCooldown(it->second, cfg_.zoneChatCooldownMs, nowMs))
            it = zoneLastPublicMs_.erase(it);
        else
            ++it;
    }

    for (auto it = botLastPublicMs_.begin(); it != botLastPublicMs_.end();)
    {
        if (!IsWithinCooldown(it->second, cfg_.botPublicChatCooldownMs, nowMs))
            it = botLastPublicMs_.erase(it);
        else
            ++it;
    }

    for (auto it = lastNonWhisperReplyByBot_.begin(); it != lastNonWhisperReplyByBot_.end();)
    {
        if (!IsWithinCooldown(it->second, cfg_.botReplyCooldownMs, nowMs))
            it = lastNonWhisperReplyByBot_.erase(it);
        else
            ++it;
    }

    for (auto it = lastDirectedReplyByPair_.begin(); it != lastDirectedReplyByPair_.end();)
    {
        if (!IsWithinCooldown(it->second, cfg_.directedSayCooldownMs, nowMs))
            it = lastDirectedReplyByPair_.erase(it);
        else
            ++it;
    }
}

} // namespace Brain
} // namespace TortoiseBots
