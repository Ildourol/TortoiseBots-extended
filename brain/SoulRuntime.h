#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "BrainTypes.h"

namespace TortoiseBots
{
namespace Brain
{

class SoulRuntime
{
public:
    static constexpr size_t kReceiptRingCapacity = 6;
    static constexpr size_t kPermitRingCapacity = 1024;
    static constexpr uint64_t kPermitTtlMs = 5000;
    static constexpr uint64_t kRoutineCoalesceMs = 60000;
    static constexpr uint64_t kBackgroundCoalesceMs = 900000;
    static constexpr size_t kMaxInboxDepthPerBot = 32;
    static constexpr size_t kMaxMemoriesPerBot = 64;
    static constexpr uint64_t kEventAgingStepMs = 60000;

    SoulRuntime();

    // Boot & actor generation fencing
    uint64_t BootId() const;
    uint32_t GetActorGeneration(uint64_t botGuid) const;
    uint32_t BumpActorGeneration(uint64_t botGuid);

    // Execution Lease Manager
    ExecutionLease IssueLease(
        uint64_t botGuid,
        uint64_t activityId,
        uint64_t targetId,
        IntentKind intent,
        const std::string& adapter,
        uint64_t nowMs,
        uint64_t ttlMs);
    bool ActivateLease(uint64_t botGuid, uint64_t leaseId, uint64_t nowMs);
    bool CompleteLease(
        uint64_t botGuid,
        uint64_t leaseId,
        bool success,
        const std::string& note,
        uint64_t nowMs);
    bool CancelLease(
        uint64_t botGuid,
        uint64_t leaseId,
        const std::string& reason,
        uint64_t nowMs);
    bool MarkLeaseIndeterminate(
        uint64_t botGuid,
        uint64_t leaseId,
        const std::string& reason,
        uint64_t nowMs);
    uint32_t ExpireStaleLeases(uint64_t nowMs);
    bool IsActivityBlockedByIndeterminate(uint64_t botGuid, uint64_t activityId) const;
    bool ReconcileIndeterminate(uint64_t botGuid, uint64_t activityId);
    std::optional<ExecutionLease> GetActiveLease(uint64_t botGuid) const;
    std::vector<ExecutionLease> GetRecentReceipts(uint64_t botGuid) const;

    // Single-use Permit & Replay Ring (1,024 decision IDs, 5,000 ms TTL)
    bool TryConsumePermit(uint64_t decisionId, uint64_t nowMs);

    // Priority Event Inbox with Coalescing & Refusal Suppression
    bool EnqueueEvent(const InboxEvent& ev, uint64_t nowMs);
    void RecordRefusal(
        uint64_t botGuid,
        uint64_t coalescingKey,
        uint64_t nowMs,
        uint64_t suppressMs);
    bool IsRefusalSuppressed(
        uint64_t botGuid,
        uint64_t coalescingKey,
        uint64_t nowMs) const;
    std::optional<InboxEvent> PopHighestPriorityEvent(uint64_t botGuid, uint64_t nowMs);

    // Audience-Isolated Memory Buffer
    void AddMemory(const MemoryEntry& entry);
    std::vector<MemoryEntry> QueryMemories(
        uint64_t botGuid,
        MemoryAudience targetAudience,
        uint64_t peerGuid,
        size_t maxCount = 12) const;

    // Lifecycle
    void ClearBot(uint64_t botGuid);
    size_t TrackedBotCount() const;

private:
    struct PermitEntry
    {
        uint64_t decisionId = 0;
        uint64_t consumedAtMs = 0;
    };

    struct BotState
    {
        uint32_t actorGeneration = 1;
        std::optional<ExecutionLease> activeLease;
        std::deque<ExecutionLease> receipts;
        std::unordered_set<uint64_t> indeterminateActivities;
        std::vector<InboxEvent> inbox;
        std::unordered_map<uint64_t, uint64_t> lastCoalesceMs;
        std::unordered_map<uint64_t, uint64_t> refusalSuppressUntilMs;
        std::deque<MemoryEntry> memories;
    };

    static uint64_t GenerateBootId();
    static uint64_t AddTimeSaturating(uint64_t baseMs, uint64_t deltaMs);
    static void PushReceipt(BotState& bot, const ExecutionLease& lease);
    static bool IsRefusalSuppressedUnlocked(
        const BotState& bot,
        uint64_t coalescingKey,
        uint64_t nowMs);
    static bool IsMemoryVisible(
        const MemoryEntry& entry,
        MemoryAudience targetAudience,
        uint64_t peerGuid);
    static uint64_t ComputeEffectivePriority(const InboxEvent& ev, uint64_t nowMs);

    BotState& GetOrCreateBot(uint64_t botGuid);
    const BotState* FindBot(uint64_t botGuid) const;
    BotState* FindBotMutable(uint64_t botGuid);
    bool ValidateActiveLeaseForTransition(
        const BotState& bot,
        uint64_t leaseId) const;
    void PruneExpiredPermits(uint64_t nowMs);

    mutable std::mutex mutex_;
    uint64_t bootId_ = 1;
    uint64_t nextLeaseId_ = 1;
    uint64_t nextEventId_ = 1;
    uint64_t nextMemoryId_ = 1;
    std::unordered_map<uint64_t, BotState> bots_;
    std::deque<PermitEntry> permitRing_;
    std::unordered_map<uint64_t, uint64_t> permitMap_;
};

} // namespace Brain
} // namespace TortoiseBots
