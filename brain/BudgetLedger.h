#pragma once

#include "BrainTypes.h"

#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace TortoiseBots
{
namespace Brain
{

class BudgetLedger
{
public:
    struct Reservation
    {
        uint64_t id = 0;
        double reservedUsd = 0.0;
        uint32_t utcDay = 0;
        bool interactive = false;
        bool active = false;
    };

    struct DailyStats
    {
        uint32_t utcDay = 0;
        double budgetUsd = 0.0;
        double reservedUsd = 0.0;
        double spentUsd = 0.0;
        uint64_t callsCompleted = 0;
        uint64_t inputTokens = 0;
        uint64_t outputTokens = 0;
        uint64_t deniedCount = 0;
        uint64_t circuitBreakerTrips = 0;
        bool breakerOpen = false;
        uint64_t breakerOpenUntilMs = 0;
    };

    BudgetLedger() = default;

    void Configure(const LlmBrainConfig& cfg);

    static uint32_t ComputeUtcDayKey(uint64_t unixTimeMs);

    Reservation TryReserve(double estimatedUsd, bool interactive, uint64_t nowMs);
    void CommitReservation(uint64_t reservationId, double actualUsd, uint64_t inputTokens, uint64_t outputTokens, uint64_t nowMs);
    void ReleaseReservation(uint64_t reservationId);

    void RecordProviderHttpError(int httpStatus, uint64_t nowMs);
    void RecordProviderSuccess();
    bool IsCircuitBreakerOpen(uint64_t nowMs) const;

    DailyStats GetDailyStats(uint64_t nowMs) const;

private:
    void RolloverIfNeededLocked(uint64_t nowMs);
    bool IsCircuitBreakerOpenLocked(uint64_t nowMs) const;

    mutable std::mutex mutex_;

    double dailyBudgetUsd_ = 0.0;
    double interactiveReserveFraction_ = 0.10;
    uint32_t circuitBreakerBaseMs_ = 30000;
    uint32_t circuitBreakerMaxMs_ = 900000;

    uint32_t currentDay_ = 0;
    double reservedUsd_ = 0.0;
    double spentUsd_ = 0.0;
    uint64_t callsCompleted_ = 0;
    uint64_t inputTokens_ = 0;
    uint64_t outputTokens_ = 0;
    uint64_t deniedCount_ = 0;
    uint64_t circuitBreakerTrips_ = 0;

    uint32_t consecutiveFailures_ = 0;
    uint64_t breakerOpenUntilMs_ = 0;

    uint64_t nextReservationId_ = 1;
    std::unordered_map<uint64_t, Reservation> activeReservations_;
};

} // namespace Brain
} // namespace TortoiseBots
