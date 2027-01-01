#pragma once

// Optional, zero-dependency, non-real-time event sink for completed or ended
// dungeon/raid runs. Keeps TortoiseBots-extended 100% standalone (zero LLM or
// mod-twow-azeroth-friend dependency): external listeners may register a
// fire-and-forget callback to record episodic memories or social stats outside
// the combat tick loop.

#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace TortoiseBots
{

enum class DungeonRunOutcome : uint8_t
{
    Completed = 0,
    PausedWipes,
    Abandoned
};

struct DungeonRunSummaryEvent
{
    uint64_t runId = 0;
    uint32_t mapId = 0;
    std::string planName;
    DungeonRunOutcome outcome = DungeonRunOutcome::Abandoned;
    uint32_t bossesKilled = 0;
    uint32_t wipeCount = 0;
    uint32_t durationSec = 0;
    std::string wipeStepHint;
    std::vector<uint64_t> memberGuids;
};

using DungeonRunEventCallback = std::function<void(DungeonRunSummaryEvent const&)>;

class DungeonRunEventSink
{
public:
    static DungeonRunEventSink& Instance()
    {
        static DungeonRunEventSink s_instance;
        return s_instance;
    }

    void SetCallback(DungeonRunEventCallback cb)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_callback = std::move(cb);
    }

    void Emit(DungeonRunSummaryEvent const& ev) const
    {
        DungeonRunEventCallback cb;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            cb = m_callback;
        }
        if (cb)
            cb(ev);
    }

private:
    DungeonRunEventSink() = default;
    mutable std::mutex m_mutex;
    DungeonRunEventCallback m_callback;
};

} // namespace TortoiseBots
