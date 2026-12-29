#include "SoulRuntime.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <limits>

namespace TortoiseBots
{
namespace Brain
{

namespace
{
std::atomic<uint64_t> g_bootCounter{1};
} // namespace

SoulRuntime::SoulRuntime()
    : bootId_(GenerateBootId())
{
}

uint64_t SoulRuntime::GenerateBootId()
{
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const uint64_t ticks = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
    const uint64_t seq = g_bootCounter.fetch_add(1, std::memory_order_relaxed);
    uint64_t id = ticks ^ (seq * 0x9E3779B97F4A7C15ULL);
    if (id == 0)
    {
        id = seq != 0 ? seq : 1;
    }
    return id;
}

uint64_t SoulRuntime::AddTimeSaturating(uint64_t baseMs, uint64_t deltaMs)
{
    constexpr uint64_t kMax = std::numeric_limits<uint64_t>::max();
    if (deltaMs > kMax - baseMs)
    {
        return kMax;
    }
    return baseMs + deltaMs;
}

void SoulRuntime::PushReceipt(BotState& bot, const ExecutionLease& lease)
{
    bot.receipts.push_back(lease);
    while (bot.receipts.size() > kReceiptRingCapacity)
    {
        bot.receipts.pop_front();
    }
}

bool SoulRuntime::IsRefusalSuppressedUnlocked(
    const BotState& bot,
    uint64_t coalescingKey,
    uint64_t nowMs)
{
    if (coalescingKey == 0)
    {
        return false;
    }
    const auto it = bot.refusalSuppressUntilMs.find(coalescingKey);
    if (it == bot.refusalSuppressUntilMs.end())
    {
        return false;
    }
    return nowMs < it->second;
}

bool SoulRuntime::IsMemoryVisible(
    const MemoryEntry& entry,
    MemoryAudience targetAudience,
    uint64_t peerGuid)
{
    // Critical privacy invariant: PrivateWhisper entries may only ever be
    // returned to a PrivateWhisper query for the exact same peer.
    if (entry.audience == MemoryAudience::PrivateWhisper)
    {
        return targetAudience == MemoryAudience::PrivateWhisper
            && peerGuid != 0
            && entry.peerGuid == peerGuid;
    }

    switch (targetAudience)
    {
        case MemoryAudience::Public:
            return entry.audience == MemoryAudience::Public;
        case MemoryAudience::Group:
            return entry.audience == MemoryAudience::Public
                || entry.audience == MemoryAudience::Group;
        case MemoryAudience::Guild:
            return entry.audience == MemoryAudience::Public
                || entry.audience == MemoryAudience::Guild;
        case MemoryAudience::PrivateWhisper:
            return entry.audience == MemoryAudience::Public;
    }
    return false;
}

uint64_t SoulRuntime::ComputeEffectivePriority(const InboxEvent& ev, uint64_t nowMs)
{
    const uint64_t baseTier = static_cast<uint64_t>(ev.priority);
    if (ev.priority == EventPriority::Critical)
    {
        return baseTier;
    }
    if (nowMs <= ev.enqueuedAtMs)
    {
        return baseTier;
    }
    const uint64_t waitMs = nowMs - ev.enqueuedAtMs;
    const uint64_t agingBonus = waitMs / kEventAgingStepMs;
    const uint64_t maxNonCriticalTier = static_cast<uint64_t>(EventPriority::Critical);
    const uint64_t boosted = baseTier + agingBonus;
    return boosted > maxNonCriticalTier ? maxNonCriticalTier : boosted;
}

SoulRuntime::BotState& SoulRuntime::GetOrCreateBot(uint64_t botGuid)
{
    return bots_[botGuid];
}

const SoulRuntime::BotState* SoulRuntime::FindBot(uint64_t botGuid) const
{
    const auto it = bots_.find(botGuid);
    return it == bots_.end() ? nullptr : &it->second;
}

SoulRuntime::BotState* SoulRuntime::FindBotMutable(uint64_t botGuid)
{
    const auto it = bots_.find(botGuid);
    return it == bots_.end() ? nullptr : &it->second;
}

bool SoulRuntime::ValidateActiveLeaseForTransition(
    const BotState& bot,
    uint64_t leaseId) const
{
    if (!bot.activeLease.has_value())
    {
        return false;
    }
    const ExecutionLease& lease = *bot.activeLease;
    if (lease.leaseId != leaseId)
    {
        return false;
    }
    if (lease.bootId != bootId_ || lease.actorGeneration != bot.actorGeneration)
    {
        return false;
    }
    return lease.state == LeaseState::Issued || lease.state == LeaseState::Active;
}

void SoulRuntime::PruneExpiredPermits(uint64_t nowMs)
{
    while (!permitRing_.empty())
    {
        const PermitEntry& front = permitRing_.front();
        if (nowMs >= front.consumedAtMs && (nowMs - front.consumedAtMs) >= kPermitTtlMs)
        {
            const auto it = permitMap_.find(front.decisionId);
            if (it != permitMap_.end() && it->second == front.consumedAtMs)
            {
                permitMap_.erase(it);
            }
            permitRing_.pop_front();
        }
        else
        {
            break;
        }
    }
}

uint64_t SoulRuntime::BootId() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return bootId_;
}

uint32_t SoulRuntime::GetActorGeneration(uint64_t botGuid) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const BotState* bot = FindBot(botGuid);
    return bot != nullptr ? bot->actorGeneration : 0;
}

uint32_t SoulRuntime::BumpActorGeneration(uint64_t botGuid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    BotState& bot = GetOrCreateBot(botGuid);
    ++bot.actorGeneration;
    if (bot.actorGeneration == 0)
    {
        bot.actorGeneration = 1;
    }

    if (bot.activeLease.has_value())
    {
        ExecutionLease cancelled = *bot.activeLease;
        cancelled.state = LeaseState::Cancelled;
        cancelled.receiptNote = "actor_generation_bumped";
        PushReceipt(bot, cancelled);
        bot.activeLease.reset();
    }

    return bot.actorGeneration;
}

ExecutionLease SoulRuntime::IssueLease(
    uint64_t botGuid,
    uint64_t activityId,
    uint64_t targetId,
    IntentKind intent,
    const std::string& adapter,
    uint64_t nowMs,
    uint64_t ttlMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    BotState& bot = GetOrCreateBot(botGuid);

    ExecutionLease lease;
    lease.leaseId = nextLeaseId_++;
    if (lease.leaseId == 0)
    {
        lease.leaseId = nextLeaseId_++;
    }
    lease.botGuid = botGuid;
    lease.activityId = activityId;
    lease.targetId = targetId;
    lease.bootId = bootId_;
    lease.actorGeneration = bot.actorGeneration;
    lease.intent = intent;
    lease.adapter = adapter;
    lease.issuedAtMs = nowMs;
    lease.expiresAtMs = AddTimeSaturating(nowMs, ttlMs);

    if (bot.indeterminateActivities.count(activityId) != 0)
    {
        lease.state = LeaseState::Cancelled;
        lease.receiptNote = "blocked_by_indeterminate";
        PushReceipt(bot, lease);
        return lease;
    }

    if (bot.activeLease.has_value())
    {
        ExecutionLease previous = *bot.activeLease;
        if (previous.state == LeaseState::Issued || previous.state == LeaseState::Active)
        {
            previous.state = LeaseState::Cancelled;
            previous.receiptNote = "superseded_by_new_lease";
            PushReceipt(bot, previous);
        }
    }

    lease.state = LeaseState::Issued;
    bot.activeLease = lease;
    return lease;
}

bool SoulRuntime::ActivateLease(uint64_t botGuid, uint64_t leaseId, uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    BotState* bot = FindBotMutable(botGuid);
    if (bot == nullptr || !ValidateActiveLeaseForTransition(*bot, leaseId))
    {
        return false;
    }

    ExecutionLease& lease = *bot->activeLease;
    if (lease.state != LeaseState::Issued)
    {
        return false;
    }

    if (nowMs >= lease.expiresAtMs)
    {
        ExecutionLease expired = lease;
        expired.state = LeaseState::Expired;
        expired.receiptNote = "expired_before_activation";
        PushReceipt(*bot, expired);
        bot->activeLease.reset();
        return false;
    }

    lease.state = LeaseState::Active;
    return true;
}

bool SoulRuntime::CompleteLease(
    uint64_t botGuid,
    uint64_t leaseId,
    bool success,
    const std::string& note,
    uint64_t nowMs)
{
    (void)nowMs;
    std::lock_guard<std::mutex> lock(mutex_);
    BotState* bot = FindBotMutable(botGuid);
    if (bot == nullptr || !ValidateActiveLeaseForTransition(*bot, leaseId))
    {
        return false;
    }

    ExecutionLease finished = *bot->activeLease;
    finished.state = success ? LeaseState::Completed : LeaseState::Cancelled;
    finished.receiptNote = note;
    PushReceipt(*bot, finished);
    bot->activeLease.reset();
    return true;
}

bool SoulRuntime::CancelLease(
    uint64_t botGuid,
    uint64_t leaseId,
    const std::string& reason,
    uint64_t nowMs)
{
    (void)nowMs;
    std::lock_guard<std::mutex> lock(mutex_);
    BotState* bot = FindBotMutable(botGuid);
    if (bot == nullptr || !ValidateActiveLeaseForTransition(*bot, leaseId))
    {
        return false;
    }

    ExecutionLease cancelled = *bot->activeLease;
    cancelled.state = LeaseState::Cancelled;
    cancelled.receiptNote = reason;
    PushReceipt(*bot, cancelled);
    bot->activeLease.reset();
    return true;
}

bool SoulRuntime::MarkLeaseIndeterminate(
    uint64_t botGuid,
    uint64_t leaseId,
    const std::string& reason,
    uint64_t nowMs)
{
    (void)nowMs;
    std::lock_guard<std::mutex> lock(mutex_);
    BotState* bot = FindBotMutable(botGuid);
    if (bot == nullptr || !ValidateActiveLeaseForTransition(*bot, leaseId))
    {
        return false;
    }

    ExecutionLease indet = *bot->activeLease;
    indet.state = LeaseState::Indeterminate;
    indet.receiptNote = reason;
    bot->indeterminateActivities.insert(indet.activityId);
    PushReceipt(*bot, indet);
    bot->activeLease.reset();
    return true;
}

uint32_t SoulRuntime::ExpireStaleLeases(uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    uint32_t expiredCount = 0;

    for (auto& kv : bots_)
    {
        BotState& bot = kv.second;
        if (!bot.activeLease.has_value())
        {
            continue;
        }

        const ExecutionLease& current = *bot.activeLease;
        if ((current.state != LeaseState::Issued && current.state != LeaseState::Active)
            || nowMs < current.expiresAtMs)
        {
            continue;
        }

        ExecutionLease closed = current;
        if (current.state == LeaseState::Active)
        {
            closed.state = LeaseState::Indeterminate;
            closed.receiptNote = "lease_expired_while_active";
            bot.indeterminateActivities.insert(closed.activityId);
        }
        else
        {
            closed.state = LeaseState::Expired;
            closed.receiptNote = "lease_expired_before_activation";
        }

        PushReceipt(bot, closed);
        bot.activeLease.reset();
        ++expiredCount;
    }

    return expiredCount;
}

bool SoulRuntime::IsActivityBlockedByIndeterminate(
    uint64_t botGuid,
    uint64_t activityId) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const BotState* bot = FindBot(botGuid);
    if (bot == nullptr)
    {
        return false;
    }
    return bot->indeterminateActivities.count(activityId) != 0;
}

bool SoulRuntime::ReconcileIndeterminate(uint64_t botGuid, uint64_t activityId)
{
    std::lock_guard<std::mutex> lock(mutex_);
    BotState* bot = FindBotMutable(botGuid);
    if (bot == nullptr)
    {
        return false;
    }
    return bot->indeterminateActivities.erase(activityId) > 0;
}

std::optional<ExecutionLease> SoulRuntime::GetActiveLease(uint64_t botGuid) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const BotState* bot = FindBot(botGuid);
    if (bot == nullptr)
    {
        return std::nullopt;
    }
    return bot->activeLease;
}

std::vector<ExecutionLease> SoulRuntime::GetRecentReceipts(uint64_t botGuid) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const BotState* bot = FindBot(botGuid);
    if (bot == nullptr)
    {
        return {};
    }
    return std::vector<ExecutionLease>(bot->receipts.begin(), bot->receipts.end());
}

bool SoulRuntime::TryConsumePermit(uint64_t decisionId, uint64_t nowMs)
{
    if (decisionId == 0)
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    PruneExpiredPermits(nowMs);

    const auto existing = permitMap_.find(decisionId);
    if (existing != permitMap_.end())
    {
        if (nowMs < existing->second || (nowMs - existing->second) < kPermitTtlMs)
        {
            return false;
        }
    }

    while (permitRing_.size() >= kPermitRingCapacity)
    {
        const PermitEntry& oldest = permitRing_.front();
        const auto it = permitMap_.find(oldest.decisionId);
        if (it != permitMap_.end() && it->second == oldest.consumedAtMs)
        {
            permitMap_.erase(it);
        }
        permitRing_.pop_front();
    }

    permitRing_.push_back(PermitEntry{decisionId, nowMs});
    permitMap_[decisionId] = nowMs;
    return true;
}

bool SoulRuntime::EnqueueEvent(const InboxEvent& ev, uint64_t nowMs)
{
    if (ev.botGuid == 0)
    {
        return false;
    }

    // Reject self-originated events claiming PrivateWhisper audience.
    if (ev.audience == MemoryAudience::PrivateWhisper && ev.actorGuid == ev.botGuid)
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    BotState& bot = GetOrCreateBot(ev.botGuid);

    if (ev.coalescingKey != 0 && IsRefusalSuppressedUnlocked(bot, ev.coalescingKey, nowMs))
    {
        return false;
    }

    if (ev.coalescingKey != 0)
    {
        if (ev.priority == EventPriority::Background || ev.priority == EventPriority::Routine)
        {
            const uint64_t cooldownMs = ev.priority == EventPriority::Background
                ? kBackgroundCoalesceMs
                : kRoutineCoalesceMs;
            const auto lastIt = bot.lastCoalesceMs.find(ev.coalescingKey);
            if (lastIt != bot.lastCoalesceMs.end())
            {
                if (nowMs < lastIt->second || (nowMs - lastIt->second) < cooldownMs)
                {
                    return false;
                }
            }
        }
        else
        {
            const bool alreadyPending = std::any_of(
                bot.inbox.begin(),
                bot.inbox.end(),
                [&ev](const InboxEvent& queued)
                {
                    return queued.coalescingKey == ev.coalescingKey;
                });
            if (alreadyPending)
            {
                return false;
            }
        }
    }

    if (bot.inbox.size() >= kMaxInboxDepthPerBot)
    {
        auto victim = bot.inbox.begin();
        for (auto it = bot.inbox.begin() + 1; it != bot.inbox.end(); ++it)
        {
            if (it->priority < victim->priority
                || (it->priority == victim->priority && it->enqueuedAtMs < victim->enqueuedAtMs))
            {
                victim = it;
            }
        }

        if (ev.priority <= victim->priority)
        {
            return false;
        }
        bot.inbox.erase(victim);
    }

    InboxEvent stored = ev;
    if (stored.eventId == 0)
    {
        stored.eventId = nextEventId_++;
        if (stored.eventId == 0)
        {
            stored.eventId = nextEventId_++;
        }
    }
    if (stored.enqueuedAtMs == 0)
    {
        stored.enqueuedAtMs = nowMs;
    }

    bot.inbox.push_back(std::move(stored));
    if (ev.coalescingKey != 0)
    {
        bot.lastCoalesceMs[ev.coalescingKey] = nowMs;
    }
    return true;
}

void SoulRuntime::RecordRefusal(
    uint64_t botGuid,
    uint64_t coalescingKey,
    uint64_t nowMs,
    uint64_t suppressMs)
{
    if (botGuid == 0 || coalescingKey == 0)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    BotState& bot = GetOrCreateBot(botGuid);
    bot.refusalSuppressUntilMs[coalescingKey] = AddTimeSaturating(nowMs, suppressMs);
}

bool SoulRuntime::IsRefusalSuppressed(
    uint64_t botGuid,
    uint64_t coalescingKey,
    uint64_t nowMs) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    const BotState* bot = FindBot(botGuid);
    if (bot == nullptr)
    {
        return false;
    }
    return IsRefusalSuppressedUnlocked(*bot, coalescingKey, nowMs);
}

std::optional<InboxEvent> SoulRuntime::PopHighestPriorityEvent(
    uint64_t botGuid,
    uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    BotState* bot = FindBotMutable(botGuid);
    if (bot == nullptr || bot->inbox.empty())
    {
        return std::nullopt;
    }

    auto best = bot->inbox.begin();
    uint64_t bestEffective = ComputeEffectivePriority(*best, nowMs);

    for (auto it = bot->inbox.begin() + 1; it != bot->inbox.end(); ++it)
    {
        const uint64_t eff = ComputeEffectivePriority(*it, nowMs);
        bool isBetter = false;
        if (eff != bestEffective)
        {
            isBetter = eff > bestEffective;
        }
        else if (it->enqueuedAtMs != best->enqueuedAtMs)
        {
            isBetter = it->enqueuedAtMs < best->enqueuedAtMs;
        }
        else
        {
            isBetter = it->priority > best->priority;
        }

        if (isBetter)
        {
            best = it;
            bestEffective = eff;
        }
    }

    InboxEvent result = std::move(*best);
    bot->inbox.erase(best);
    return result;
}

void SoulRuntime::AddMemory(const MemoryEntry& entry)
{
    if (entry.botGuid == 0)
    {
        return;
    }

    // Reject self-originated or peerless entries claiming PrivateWhisper.
    if (entry.audience == MemoryAudience::PrivateWhisper
        && (entry.peerGuid == 0 || entry.peerGuid == entry.botGuid))
    {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    BotState& bot = GetOrCreateBot(entry.botGuid);

    MemoryEntry stored = entry;
    if (stored.id == 0)
    {
        stored.id = nextMemoryId_++;
        if (stored.id == 0)
        {
            stored.id = nextMemoryId_++;
        }
    }

    bot.memories.push_back(std::move(stored));
    while (bot.memories.size() > kMaxMemoriesPerBot)
    {
        bot.memories.pop_front();
    }
}

std::vector<MemoryEntry> SoulRuntime::QueryMemories(
    uint64_t botGuid,
    MemoryAudience targetAudience,
    uint64_t peerGuid,
    size_t maxCount) const
{
    if (maxCount == 0)
    {
        return {};
    }

    std::lock_guard<std::mutex> lock(mutex_);
    const BotState* bot = FindBot(botGuid);
    if (bot == nullptr || bot->memories.empty())
    {
        return {};
    }

    std::vector<MemoryEntry> matches;
    matches.reserve((std::min)(maxCount, bot->memories.size()));

    for (auto it = bot->memories.rbegin(); it != bot->memories.rend(); ++it)
    {
        if (IsMemoryVisible(*it, targetAudience, peerGuid))
        {
            matches.push_back(*it);
            if (matches.size() >= maxCount)
            {
                break;
            }
        }
    }

    std::reverse(matches.begin(), matches.end());
    return matches;
}

void SoulRuntime::ClearBot(uint64_t botGuid)
{
    std::lock_guard<std::mutex> lock(mutex_);
    bots_.erase(botGuid);
}

size_t SoulRuntime::TrackedBotCount() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return bots_.size();
}

} // namespace Brain
} // namespace TortoiseBots
