#pragma once

// Pure clean-room patrol intersection estimator (zero core/VMaNGOS dependencies).
// Predicts whether a moving patrol will pass inside aggroRadius of a pull point
// during the next horizonSec seconds so tanks wait cleanly instead of pulling
// into an incoming patrol.

#include <algorithm>
#include <cmath>

namespace TortoiseBots
{
namespace PatrolIntercept
{

struct Point2D
{
    float x = 0.0f;
    float y = 0.0f;
};

struct PatrolMotion
{
    Point2D pos;
    float dirX = 0.0f;
    float dirY = 0.0f;
    float speedYdsPerSec = 0.0f;
};

// Returns minimum squared distance from pullPoint to the patrol segment over [0, horizonSec].
inline float MinDistSqToPull(Point2D pullPoint, PatrolMotion const& patrol, float horizonSec) noexcept
{
    if (horizonSec <= 0.0f || patrol.speedYdsPerSec <= 0.0f)
    {
        float dx = patrol.pos.x - pullPoint.x;
        float dy = patrol.pos.y - pullPoint.y;
        return dx * dx + dy * dy;
    }

    float len = std::sqrt(patrol.dirX * patrol.dirX + patrol.dirY * patrol.dirY);
    if (len <= 1e-5f)
    {
        float dx = patrol.pos.x - pullPoint.x;
        float dy = patrol.pos.y - pullPoint.y;
        return dx * dx + dy * dy;
    }

    float vx = (patrol.dirX / len) * patrol.speedYdsPerSec * horizonSec;
    float vy = (patrol.dirY / len) * patrol.speedYdsPerSec * horizonSec;
    float segLenSq = vx * vx + vy * vy;
    if (segLenSq <= 1e-10f)
    {
        float dx = patrol.pos.x - pullPoint.x;
        float dy = patrol.pos.y - pullPoint.y;
        return dx * dx + dy * dy;
    }

    float wx = pullPoint.x - patrol.pos.x;
    float wy = pullPoint.y - patrol.pos.y;
    float t = (wx * vx + wy * vy) / segLenSq;
    t = std::max(0.0f, std::min(1.0f, t));

    float closestX = patrol.pos.x + t * vx;
    float closestY = patrol.pos.y + t * vy;
    float dx = closestX - pullPoint.x;
    float dy = closestY - pullPoint.y;
    return dx * dx + dy * dy;
}

inline bool WillInterceptPull(Point2D pullPoint,
                              float aggroRadiusYd,
                              PatrolMotion const& patrol,
                              float horizonSec) noexcept
{
    if (aggroRadiusYd <= 0.0f)
        return false;
    return MinDistSqToPull(pullPoint, patrol, horizonSec) <= (aggroRadiusYd * aggroRadiusYd);
}

} // namespace PatrolIntercept
} // namespace TortoiseBots
