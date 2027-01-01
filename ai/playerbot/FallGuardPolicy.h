#pragma once

// Pure clean-room FallGuard policy (zero core/VMaNGOS dependencies).
// Detects void falls, sustained under-floor sinking, and unexpected vertical
// drops in dungeons, with debounce and burst rate-limiting so bots recover
// cleanly to their last grounded navmesh position instead of falling forever.

#include <cstdint>

namespace TortoiseBots
{
namespace FallGuard
{

constexpr float kSafeGroundToleranceYd = 1.0f;
constexpr float kOverheadFloorSunkYd = 3.0f;
constexpr float kUnexpectedDropYd = 12.0f;
constexpr float kInvalidHeight = -200000.0f;
constexpr uint32_t kSunkDebounceMs = 500;
constexpr uint32_t kCooldownMs = 2000;
constexpr uint32_t kBurstWindowMs = 30000;
constexpr uint32_t kMaxRecoveriesPerWindow = 5;

enum class Action : uint8_t
{
    None = 0,
    RecoverVoid,
    RecoverSunk,
    RecoverDrop
};

struct Sample
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float groundZ = 0.0f;
    bool hasGround = false;
    bool overheadFloor = false;
    bool exempt = false; // swimming, flying, transport, charge/effect motion, dead
    uint32_t nowMs = 0;
};

struct Decision
{
    Action action = Action::None;
    float safeX = 0.0f;
    float safeY = 0.0f;
    float safeZ = 0.0f;
};

class Tracker
{
public:
    Decision Update(Sample const& s) noexcept
    {
        Decision out;
        if (s.exempt)
        {
            m_hasSunkSince = false;
            return out;
        }

        if (s.hasGround && !s.overheadFloor && (s.z - s.groundZ) <= kSafeGroundToleranceYd &&
            (s.z - s.groundZ) >= -kSafeGroundToleranceYd)
        {
            m_hasSafe = true;
            m_safeX = s.x;
            m_safeY = s.y;
            m_safeZ = s.z;
            m_hasSunkSince = false;
            return out;
        }

        if (!m_hasSafe)
            return out;

        if (!CanRecover(s.nowMs))
            return out;

        Action triggered = Action::None;
        if (s.z <= kInvalidHeight)
            triggered = Action::RecoverVoid;
        else if (s.overheadFloor && s.hasGround && (s.groundZ - s.z) > kOverheadFloorSunkYd)
        {
            if (!m_hasSunkSince)
            {
                m_hasSunkSince = true;
                m_sunkSinceMs = s.nowMs;
            }
            else if (static_cast<uint32_t>(s.nowMs - m_sunkSinceMs) >= kSunkDebounceMs)
                triggered = Action::RecoverSunk;
        }
        else if ((m_safeZ - s.z) > kUnexpectedDropYd)
        {
            triggered = Action::RecoverDrop;
        }
        else
        {
            m_hasSunkSince = false;
        }

        if (triggered != Action::None)
        {
            m_hasSunkSince = false;
            m_hasLastRecover = true;
            m_lastRecoverMs = s.nowMs;
            if (!m_hasWindowStart || static_cast<uint32_t>(s.nowMs - m_windowStartMs) > kBurstWindowMs)
            {
                m_hasWindowStart = true;
                m_windowStartMs = s.nowMs;
                m_recoveriesInWindow = 0;
            }
            ++m_recoveriesInWindow;
            out.action = triggered;
            out.safeX = m_safeX;
            out.safeY = m_safeY;
            out.safeZ = m_safeZ;
        }
        return out;
    }

    bool HasSafePoint() const noexcept { return m_hasSafe; }
    void Reset() noexcept { *this = Tracker{}; }

private:
    bool CanRecover(uint32_t nowMs) const noexcept
    {
        if (m_hasLastRecover && static_cast<uint32_t>(nowMs - m_lastRecoverMs) < kCooldownMs)
            return false;
        if (m_hasWindowStart && static_cast<uint32_t>(nowMs - m_windowStartMs) <= kBurstWindowMs &&
            m_recoveriesInWindow >= kMaxRecoveriesPerWindow)
            return false;
        return true;
    }

    bool m_hasSafe = false;
    bool m_hasSunkSince = false;
    bool m_hasLastRecover = false;
    bool m_hasWindowStart = false;
    float m_safeX = 0.0f;
    float m_safeY = 0.0f;
    float m_safeZ = 0.0f;
    uint32_t m_sunkSinceMs = 0;
    uint32_t m_lastRecoverMs = 0;
    uint32_t m_windowStartMs = 0;
    uint32_t m_recoveriesInWindow = 0;
};

} // namespace FallGuard
} // namespace TortoiseBots
