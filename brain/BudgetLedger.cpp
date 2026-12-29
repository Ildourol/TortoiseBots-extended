#include "BudgetLedger.h"

#include <algorithm>
#include <cmath>
#include <ctime>

namespace TortoiseBots
{
namespace Brain
{

namespace
{
bool IsCircuitBreakerTriggerStatus(int httpStatus)
{
    switch (httpStatus)
    {
        case 401:
        case 402:
        case 403:
        case 404:
        case 429:
            return true;
        default:
            return httpStatus >= 500 && httpStatus <= 599;
    }
}
} // namespace

void BudgetLedger::Configure(const LlmBrainConfig& cfg)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (std::isfinite(cfg.dailyBudgetUsd) && cfg.dailyBudgetUsd > 0.0)
        dailyBudgetUsd_ = cfg.dailyBudgetUsd;
    else
        dailyBudgetUsd_ = 0.0;

    if (std::isfinite(cfg.interactiveReserveFraction))
        interactiveReserveFraction_ = (std::max)(0.0, (std::min)(1.0, cfg.interactiveReserveFraction));
    else
        interactiveReserveFraction_ = 0.10;

    circuitBreakerBaseMs_ = cfg.circuitBreakerBaseMs;
    circuitBreakerMaxMs_ = cfg.circuitBreakerMaxMs;
}

uint32_t BudgetLedger::ComputeUtcDayKey(uint64_t unixTimeMs)
{
    const std::time_t secs = static_cast<std::time_t>(unixTimeMs / 1000ULL);
    std::tm utcTm{};

#if defined(_WIN32)
    if (gmtime_s(&utcTm, &secs) != 0)
        return 0;
#else
    if (gmtime_r(&secs, &utcTm) == nullptr)
        return 0;
#endif

    const uint32_t year = static_cast<uint32_t>(utcTm.tm_year + 1900);
    const uint32_t month = static_cast<uint32_t>(utcTm.tm_mon + 1);
    const uint32_t day = static_cast<uint32_t>(utcTm.tm_mday);
    return year * 10000U + month * 100U + day;
}

void BudgetLedger::RolloverIfNeededLocked(uint64_t nowMs)
{
    const uint32_t dayKey = ComputeUtcDayKey(nowMs);
    if (dayKey == 0 || dayKey <= currentDay_)
        return;

    currentDay_ = dayKey;
    reservedUsd_ = 0.0;
    spentUsd_ = 0.0;
    callsCompleted_ = 0;
    inputTokens_ = 0;
    outputTokens_ = 0;
    deniedCount_ = 0;
    circuitBreakerTrips_ = 0;
}

bool BudgetLedger::IsCircuitBreakerOpenLocked(uint64_t nowMs) const
{
    return breakerOpenUntilMs_ != 0 && nowMs < breakerOpenUntilMs_;
}

BudgetLedger::Reservation BudgetLedger::TryReserve(double estimatedUsd, bool interactive, uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    RolloverIfNeededLocked(nowMs);

    Reservation denied{};

    if (dailyBudgetUsd_ <= 0.0)
    {
        ++deniedCount_;
        return denied;
    }

    if (IsCircuitBreakerOpenLocked(nowMs))
    {
        ++deniedCount_;
        return denied;
    }

    if (!std::isfinite(estimatedUsd) || estimatedUsd < 0.0)
    {
        ++deniedCount_;
        return denied;
    }

    const double allowedLimit = interactive
        ? dailyBudgetUsd_
        : dailyBudgetUsd_ * (1.0 - interactiveReserveFraction_);

    if (spentUsd_ + reservedUsd_ + estimatedUsd > allowedLimit)
    {
        ++deniedCount_;
        return denied;
    }

    Reservation res{};
    res.id = nextReservationId_++;
    res.reservedUsd = estimatedUsd;
    res.utcDay = currentDay_;
    res.interactive = interactive;
    res.active = true;

    reservedUsd_ += estimatedUsd;
    activeReservations_.emplace(res.id, res);
    return res;
}

void BudgetLedger::CommitReservation(uint64_t reservationId, double actualUsd, uint64_t inputTokens, uint64_t outputTokens, uint64_t nowMs)
{
    std::lock_guard<std::mutex> lock(mutex_);
    RolloverIfNeededLocked(nowMs);

    const auto it = activeReservations_.find(reservationId);
    if (it == activeReservations_.end())
        return;

    const Reservation res = it->second;
    activeReservations_.erase(it);

    if (res.utcDay == currentDay_)
        reservedUsd_ = (std::max)(0.0, reservedUsd_ - res.reservedUsd);

    const double safeActual = (std::isfinite(actualUsd) && actualUsd > 0.0) ? actualUsd : 0.0;
    spentUsd_ += safeActual;
    ++callsCompleted_;
    inputTokens_ += inputTokens;
    outputTokens_ += outputTokens;
}

void BudgetLedger::ReleaseReservation(uint64_t reservationId)
{
    std::lock_guard<std::mutex> lock(mutex_);

    const auto it = activeReservations_.find(reservationId);
    if (it == activeReservations_.end())
        return;

    const Reservation res = it->second;
    activeReservations_.erase(it);

    if (res.utcDay == currentDay_)
        reservedUsd_ = (std::max)(0.0, reservedUsd_ - res.reservedUsd);
}

void BudgetLedger::RecordProviderHttpError(int httpStatus, uint64_t nowMs)
{
    if (!IsCircuitBreakerTriggerStatus(httpStatus))
        return;

    std::lock_guard<std::mutex> lock(mutex_);
    RolloverIfNeededLocked(nowMs);

    ++consecutiveFailures_;

    if (circuitBreakerMaxMs_ == 0)
        return;

    uint64_t backoffMs = circuitBreakerBaseMs_;
    for (uint32_t i = 1; i < consecutiveFailures_ && backoffMs < circuitBreakerMaxMs_; ++i)
    {
        if (backoffMs > circuitBreakerMaxMs_ / 2)
            backoffMs = circuitBreakerMaxMs_;
        else
            backoffMs *= 2;
    }

    if (backoffMs > circuitBreakerMaxMs_)
        backoffMs = circuitBreakerMaxMs_;

    breakerOpenUntilMs_ = nowMs + backoffMs;
    ++circuitBreakerTrips_;
}

void BudgetLedger::RecordProviderSuccess()
{
    std::lock_guard<std::mutex> lock(mutex_);
    consecutiveFailures_ = 0;
    breakerOpenUntilMs_ = 0;
}

bool BudgetLedger::IsCircuitBreakerOpen(uint64_t nowMs) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return IsCircuitBreakerOpenLocked(nowMs);
}

BudgetLedger::DailyStats BudgetLedger::GetDailyStats(uint64_t nowMs) const
{
    std::lock_guard<std::mutex> lock(mutex_);

    DailyStats stats{};
    const uint32_t dayKey = ComputeUtcDayKey(nowMs);
    stats.budgetUsd = dailyBudgetUsd_;
    stats.breakerOpen = IsCircuitBreakerOpenLocked(nowMs);
    stats.breakerOpenUntilMs = stats.breakerOpen ? breakerOpenUntilMs_ : 0;

    if (dayKey != 0 && dayKey > currentDay_)
    {
        stats.utcDay = dayKey;
        return stats;
    }

    stats.utcDay = currentDay_;
    stats.reservedUsd = reservedUsd_;
    stats.spentUsd = spentUsd_;
    stats.callsCompleted = callsCompleted_;
    stats.inputTokens = inputTokens_;
    stats.outputTokens = outputTokens_;
    stats.deniedCount = deniedCount_;
    stats.circuitBreakerTrips = circuitBreakerTrips_;
    return stats;
}

} // namespace Brain
} // namespace TortoiseBots
