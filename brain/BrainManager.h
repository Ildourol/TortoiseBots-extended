#pragma once

#include "BrainTypes.h"
#include "BudgetLedger.h"
#include "ChatGuard.h"
#include "DecisionRouter.h"
#include "MarketAndWorldOrchestrator.h"
#include "SoulRuntime.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace TortoiseBots
{
namespace Brain
{

/**
 * Top-level coordinator for the AI-MMO LLM Brain subsystem inside TortoiseBots-extended.
 *
 * Pure C++17 stdlib only (no mandatory VMaNGOS headers) so it can be unit-tested
 * standalone and linked directly into the static/dynamic TortoiseBots module.
 *
 * Design guarantees:
 *  - Default off (`cfg.enabled == false`), zero runtime cost when disabled.
 *  - Zero blocking HTTP/SQL/LLM calls on the world tick (`AsyncRouterDispatcher`).
 *  - Always fails open to `LocalDriveEngine` + native Playerbot AI.
 *  - Enforces closed Vanilla 1.12.1 / Turtle WoW strategy allowlists & privacy isolation.
 */
class BrainManager
{
public:
    static BrainManager& Instance();

    BrainManager() = default;
    ~BrainManager();

    BrainManager(const BrainManager&) = delete;
    BrainManager& operator=(const BrainManager&) = delete;

    void Initialize(const LlmBrainConfig& cfg,
                    std::shared_ptr<IDecisionHttpTransport> transport = nullptr);
    void Shutdown();

    bool IsEnabled() const;
    LlmBrainConfig GetConfig() const;
    void SetEnabled(bool enabled);
    bool SetRouterMode(RouterMode mode);

    // Periodic world-thread tick (non-blocking).
    void Update(uint32_t diffMs, uint64_t nowMs, uint32_t humansOnline);

    // Soul lifecycle & snapshot sync.
    SoulSnapshot RegisterOrGetSoul(uint64_t botGuid,
                                   const std::string& name,
                                   uint8_t playerClass,
                                   uint8_t race,
                                   uint8_t team,
                                   uint8_t level);
    void OnBotLogin(uint64_t botGuid,
                    const std::string& name,
                    uint8_t playerClass,
                    uint8_t race,
                    uint8_t team,
                    uint8_t level,
                    uint64_t nowMs);
    void OnBotLogout(uint64_t botGuid);
    void UpdateSnapshot(const SoulSnapshot& snap);

    // Event ingestion (non-blocking).
    void OnOutcome(const OutcomeEvent& ev);
    void OnAuctionEvent(const AuctionOutcomeEvent& ev);
    bool OnIncomingChat(uint64_t botGuid,
                        uint64_t speakerGuid,
                        const std::string& speakerName,
                        const std::string& rawMessage,
                        MemoryAudience audience,
                        bool isBotSpeaker,
                        uint32_t chainDepth,
                        uint64_t nowMs);

    // Decision submission (dispatches async or runs instant local drive).
    bool RequestDecision(uint64_t botGuid, bool interactive, uint64_t nowMs);
    uint32_t DrainCompletedDecisions(uint64_t nowMs);

    // Pending strategy delta consumption (world thread applies via Engine::ChangeStrategy).
    bool ConsumePendingStrategyDelta(uint64_t botGuid, StrategyDelta& outDelta);

    // Sub-system accessors (for BotCommands / tests / adapters).
    SoulRuntime& Souls() { return m_soulRuntime; }
    ChatGuard& Chat() { return m_chatGuard; }
    MarketAndWorldOrchestrator& World() { return m_world; }
    std::shared_ptr<BudgetLedger> Budget() const { return m_budget; }

    // Diagnostics & Inspector JSON summaries (privacy-safe; zero secrets).
    std::string BuildStatusSummary(uint64_t nowMs) const;
    std::string BuildSoulInspectorJson(uint64_t botGuid, uint64_t nowMs) const;
    std::vector<uint64_t> CollectOrphanEvacuations(uint64_t nowMs);

private:
    void ApplyDecisionLocked(uint64_t botGuid, const DecisionResult& result, uint64_t nowMs);

    mutable std::mutex m_mutex;
    LlmBrainConfig m_cfg;
    bool m_initialized = false;

    uint64_t m_nextDecisionId = 1;
    uint64_t m_nextLeaseActivityId = 1;
    uint64_t m_lastMarketDecayMs = 0;
    uint64_t m_lastChatPruneMs = 0;
    uint64_t m_totalDecisionsApplied = 0;
    uint64_t m_totalFallbacks = 0;

    std::unordered_map<uint64_t, SoulSnapshot> m_souls;
    std::unordered_map<uint64_t, uint64_t> m_lastDecisionMs;
    std::unordered_map<uint64_t, StrategyDelta> m_pendingDeltas;

    SoulRuntime m_soulRuntime;
    ChatGuard m_chatGuard;
    MarketAndWorldOrchestrator m_world;
    std::shared_ptr<BudgetLedger> m_budget = std::make_shared<BudgetLedger>();
    std::shared_ptr<IDecisionHttpTransport> m_transport;
    std::shared_ptr<IDecisionRouter> m_router;
    std::unique_ptr<AsyncRouterDispatcher> m_dispatcher;
};

} // namespace Brain
} // namespace TortoiseBots
