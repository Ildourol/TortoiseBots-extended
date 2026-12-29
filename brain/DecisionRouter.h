#pragma once

#include "BrainTypes.h"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace TortoiseBots
{
namespace Brain
{

class BudgetLedger;

struct HttpRequest
{
    std::string url;
    std::string bearerToken;
    std::string jsonBody;
    uint32_t timeoutMs = 450;
    uint32_t maxResponseBytes = 24576;
};

struct HttpResponse
{
    int statusCode = 0;
    std::string body;
    std::string error;
};

class IDecisionHttpTransport
{
public:
    virtual ~IDecisionHttpTransport() = default;
    virtual HttpResponse PostJson(const HttpRequest& req) = 0;
};

class IDecisionRouter
{
public:
    virtual ~IDecisionRouter() = default;
    virtual DecisionResult Decide(const SoulSnapshot& snap,
                                  const std::vector<MemoryEntry>& context,
                                  uint64_t decisionId,
                                  uint64_t nowMs) = 0;
    virtual bool ObserveOutcome(const OutcomeEvent& ev) = 0;
    virtual bool ObserveAuction(const AuctionOutcomeEvent& ev) = 0;
};

class LocalDriveRouter final : public IDecisionRouter
{
public:
    LocalDriveRouter() = default;

    DecisionResult Decide(const SoulSnapshot& snap,
                          const std::vector<MemoryEntry>& context,
                          uint64_t decisionId,
                          uint64_t nowMs) override;
    bool ObserveOutcome(const OutcomeEvent& ev) override;
    bool ObserveAuction(const AuctionOutcomeEvent& ev) override;
};

class HttpExecutiveRouter final : public IDecisionRouter
{
public:
    HttpExecutiveRouter(LlmBrainConfig cfg,
                        std::shared_ptr<IDecisionHttpTransport> transport,
                        std::shared_ptr<BudgetLedger> budget = nullptr);

    DecisionResult Decide(const SoulSnapshot& snap,
                          const std::vector<MemoryEntry>& context,
                          uint64_t decisionId,
                          uint64_t nowMs) override;
    bool ObserveOutcome(const OutcomeEvent& ev) override;
    bool ObserveAuction(const AuctionOutcomeEvent& ev) override;

private:
    DecisionResult FallbackOrError(const SoulSnapshot& snap,
                                   const std::vector<MemoryEntry>& context,
                                   uint64_t decisionId,
                                   uint64_t nowMs,
                                   const char* reasonTag);

    LlmBrainConfig m_cfg;
    std::shared_ptr<IDecisionHttpTransport> m_transport;
    std::shared_ptr<BudgetLedger> m_budget;
    LocalDriveRouter m_fallback;
};

class AsyncRouterDispatcher
{
public:
    AsyncRouterDispatcher(std::shared_ptr<IDecisionRouter> router,
                          uint32_t maxInFlight = 8,
                          uint32_t reservedInteractiveSlots = 2);
    ~AsyncRouterDispatcher();

    AsyncRouterDispatcher(const AsyncRouterDispatcher&) = delete;
    AsyncRouterDispatcher& operator=(const AsyncRouterDispatcher&) = delete;
    AsyncRouterDispatcher(AsyncRouterDispatcher&&) = delete;
    AsyncRouterDispatcher& operator=(AsyncRouterDispatcher&&) = delete;

    void Start();
    void Stop();

    bool Submit(const SoulSnapshot& snap,
                const std::vector<MemoryEntry>& context,
                bool interactive,
                uint64_t decisionId,
                uint64_t nowMs);

    // Returns completed (botGuid, DecisionResult) pairs without blocking.
    std::vector<std::pair<uint64_t, DecisionResult>> DrainCompleted();

    size_t PendingCount() const;
    size_t DroppedCount() const;

private:
    struct PendingRequest
    {
        SoulSnapshot snap;
        std::vector<MemoryEntry> context;
        bool interactive = false;
        uint64_t decisionId = 0;
        uint64_t nowMs = 0;
    };

    void WorkerLoop();

    std::shared_ptr<IDecisionRouter> m_router;
    uint32_t m_maxInFlight = 8;
    uint32_t m_reservedInteractiveSlots = 2;

    mutable std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<PendingRequest> m_interactiveQueue;
    std::deque<PendingRequest> m_backgroundQueue;
    std::vector<std::pair<uint64_t, DecisionResult>> m_completed;
    size_t m_inFlightCount = 0;
    bool m_running = false;
    std::thread m_worker;

    std::atomic<size_t> m_pendingCount{0};
    std::atomic<size_t> m_droppedCount{0};
};

// Privacy-safe, UTF-8-safe, strictly bounded JSON payload builder for /v3/decide.
std::string BuildDecisionPayloadJson(const SoulSnapshot& snap,
                                     const std::vector<MemoryEntry>& context,
                                     uint64_t decisionId,
                                     size_t maxBytes);

} // namespace Brain
} // namespace TortoiseBots
