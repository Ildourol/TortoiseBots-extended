#pragma once

#include "BrainTypes.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

namespace TortoiseBots
{
namespace Brain
{

class ChatGuard
{
public:
    ChatGuard() = default;
    explicit ChatGuard(const LlmBrainConfig& cfg);

    void Configure(const LlmBrainConfig& cfg);

    static uint64_t HashTextFnv1a(const std::string& normalized);
    static std::string NormalizeAndFoldClientText(const std::string& input, size_t maxLen = 220);
    static bool IsNativeReadyCheckNoise(const std::string& message);

    void MarkSyntheticSay(uint64_t botGuid, const std::string& message, uint64_t nowMs);
    bool ConsumeSyntheticSay(uint64_t botGuid, const std::string& message, uint64_t nowMs);

    bool CanEmitPublicChat(
        uint64_t botGuid,
        uint32_t zoneId,
        const std::string& message,
        uint32_t humansOnline,
        uint64_t nowMs,
        std::string& outRejectReason) const;

    void RecordPublicChatEmitted(
        uint64_t botGuid,
        uint32_t zoneId,
        const std::string& message,
        uint64_t nowMs);

    bool CanReplyToPlayer(
        uint64_t botGuid,
        uint64_t speakerGuid,
        bool isWhisper,
        bool isBotSpeaker,
        uint32_t chainDepth,
        uint64_t nowMs,
        std::string& outRejectReason) const;

    void RecordReplyEmitted(
        uint64_t botGuid,
        uint64_t speakerGuid,
        bool isWhisper,
        uint64_t nowMs);

    void PruneExpired(uint64_t nowMs);

private:
    struct PairKey
    {
        uint64_t first = 0;
        uint64_t second = 0;

        bool operator==(const PairKey& other) const
        {
            return first == other.first && second == other.second;
        }
    };

    struct PairKeyHash
    {
        size_t operator()(const PairKey& key) const noexcept
        {
            const uint64_t mixed = key.first ^ (key.second + 0x9e3779b97f4a7c15ULL + (key.first << 6) + (key.first >> 2));
            return static_cast<size_t>(mixed);
        }
    };

    static uint64_t HashNormalizedCaseInsensitive(const std::string& message);
    static bool IsWithinCooldown(uint64_t lastMs, uint64_t cooldownMs, uint64_t nowMs);
    uint64_t DuplicateWindowMsLocked() const;
    void PruneExpiredLocked(uint64_t nowMs);

    mutable std::mutex mutex_;
    LlmBrainConfig cfg_;

    bool hasGlobalPublic_ = false;
    uint64_t lastGlobalPublicMs_ = 0;

    std::unordered_map<uint32_t, uint64_t> zoneLastPublicMs_;
    std::unordered_map<uint64_t, uint64_t> botLastPublicMs_;
    std::unordered_map<uint64_t, uint64_t> recentPublicHashes_;

    // Key: (botGuid, case-insensitive FNV-1a hash of normalized message) -> expiresAtMs
    std::unordered_map<PairKey, uint64_t, PairKeyHash> syntheticSays_;

    std::unordered_map<uint64_t, uint64_t> lastNonWhisperReplyByBot_;
    // Key: (botGuid, speakerGuid) -> last reply timestamp
    std::unordered_map<PairKey, uint64_t, PairKeyHash> lastDirectedReplyByPair_;
};

} // namespace Brain
} // namespace TortoiseBots
