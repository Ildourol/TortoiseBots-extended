#pragma once

#include "BrainTypes.h"

#include <cstdint>

namespace TortoiseBots
{
namespace Brain
{

struct CompanionProgress
{
    DriveVector drives;
    uint64_t lastProgressAtMs = 0;
    uint32_t xp = 0;
    uint32_t moneyCopper = 0;
    uint8_t level = 0;
};

/**
 * Pure C++17, stateless, deterministic drive dynamics engine.
 * Safe for hot-path invocation (zero VMaNGOS dependencies, < 0.1 ms CPU).
 */
class DriveEngine
{
public:
    static uint64_t SplitMix64(uint64_t x) noexcept;

    static DriveVector InitialDrivesFor(uint64_t botGuid, uint8_t playerClass = 0, uint8_t level = 1) noexcept;

    static void NormalizeDrives(DriveVector& d) noexcept;

    static LifeArc DeriveLifeArc(const DriveVector& d, uint8_t level, bool xpLocked) noexcept;

    static void ApplyObservedOutcome(DriveVector& d, const OutcomeEvent& outcome) noexcept;

    static void ObserveCompanionProgress(CompanionProgress& progress, uint64_t botGuid,
                                         uint8_t playerClass, uint8_t level, uint32_t xp,
                                         uint32_t moneyCopper, uint64_t nowMs) noexcept;

    static uint8_t DesiredTwinkBracket(uint8_t level, const DriveVector& d, bool emergentTwinksEnabled) noexcept;

    static bool ShouldGraduateTwink(uint8_t level, const DriveVector& d, uint32_t minutesSinceProgress) noexcept;

    static IntentKind SelectLocalIntent(const SoulSnapshot& snap, uint64_t nowMs) noexcept;

    static TacticsProfile DeriveLocalTactics(const DriveVector& d, IntentKind intent) noexcept;

    static PersonaProfile BuildSyntheticProfile(uint64_t botGuid, uint8_t playerClass, uint8_t team);

    static bool IsWithinActiveSchedule(const PersonaProfile& persona, uint8_t utcHour) noexcept;
};

} // namespace Brain
} // namespace TortoiseBots
