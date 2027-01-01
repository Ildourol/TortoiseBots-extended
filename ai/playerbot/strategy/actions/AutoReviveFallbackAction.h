#pragma once

// Complementary dead-state fallback action wired alongside RezHoldPolicy and
// DeadStrategy's existing accept/self/corpse-run actions (inspired by
// windrunner-wow fe166d6 / 8bebbab, clean-room).
// Runs at lowest dead priority (relevance - 1.0f) so real resurrections,
// soulstones, and Reincarnation always win first.

#include "Config/Config.h"
#include "playerbot/GroupMembers.h"
#include "playerbot/playerbot.h"
#include "playerbot/strategy/Action.h"
#include "../../../../runtime/AutoReviveFallbackPolicy.h"

namespace ai
{
    class AutoReviveFallbackAction : public Action
    {
    public:
        AutoReviveFallbackAction(PlayerbotAI* ai)
            : Action(ai, "auto revive fallback"), m_quietStartSec(0), m_teleportAttempts(0) {}

        bool isUsefulWhenStunned() override { return true; }

        bool Execute(Event& /*event*/) override
        {
            if (bot->IsAlive() || bot->IsHardcore())
            {
                m_quietStartSec = 0;
                m_teleportAttempts = 0;
                return false;
            }

            bool const enabled = sConfig.GetBoolDefault("AiPlayerbot.AutoReviveWithoutRezzer", true);
            if (!enabled)
            {
                m_quietStartSec = 0;
                return false;
            }

            Map* map = bot->GetMap();
            Player* master = ai->GetMaster();
            bool const inInstance = map && (map->IsDungeon() || map->IsRaid());
            bool const masterAliveSameMap = master && ai->HasRealPlayerMaster() &&
                master->IsInWorld() && master->IsAlive() &&
                map && master->GetMapId() == map->GetId() &&
                master->GetInstanceId() == map->GetInstanceId();

            if (!inInstance || !masterAliveSameMap)
            {
                m_quietStartSec = 0;
                return false;
            }

            bool partyInCombat = false;
            bool hasLivingRezzer = false;
            if (Group* group = bot->GetGroup())
            {
                for (Player* member : LiveGroupMembers(group))
                {
                    if (!member || !member->IsInWorld() ||
                        member->GetMapId() != map->GetId() ||
                        member->GetInstanceId() != map->GetInstanceId())
                        continue;
                    if (member->IsInCombat())
                        partyInCombat = true;
                    if (member->IsAlive() &&
                        (member->GetClass() == CLASS_PRIEST ||
                         member->GetClass() == CLASS_PALADIN ||
                         member->GetClass() == CLASS_SHAMAN))
                        hasLivingRezzer = true;
                }
            }

            time_t const now = time(0);
            if (partyInCombat)
            {
                m_quietStartSec = 0;
                return false;
            }
            if (!m_quietStartSec)
                m_quietStartSec = now;

            TortoiseBots::AutoReviveFallback::Inputs in;
            in.enabled = enabled;
            in.inInstance = inInstance;
            in.masterAliveSameMap = masterAliveSameMap;
            in.partyInCombat = partyInCombat;
            in.hasLivingRezzer = hasLivingRezzer;
            in.hasSelfResurrect = bot->GetUInt32Value(PLAYER_SELF_RES_SPELL) != 0;
            in.quietElapsedSec = now > m_quietStartSec ? static_cast<std::uint32_t>(now - m_quietStartSec) : 0;
            in.delaySec = static_cast<std::uint32_t>(sConfig.GetIntDefault("AiPlayerbot.AutoReviveDelay", 30));

            if (!TortoiseBots::AutoReviveFallback::ShouldAutoRevive(in))
                return false;

            if (bot->GetDistance2d(master) > TortoiseBots::AutoReviveFallback::kMasterReviveRangeYd)
            {
                if (m_teleportAttempts >= TortoiseBots::AutoReviveFallback::kMaxTeleportAttempts)
                    return false;
                ++m_teleportAttempts;
                bot->TeleportTo(master->GetMapId(), master->GetPositionX(), master->GetPositionY(), master->GetPositionZ(), master->GetOrientation());
            }

            m_quietStartSec = 0;
            m_teleportAttempts = 0;
            bot->ResurrectPlayer(0.5f);
            bot->SpawnCorpseBones();
            return true;
        }

    private:
        time_t m_quietStartSec;
        std::uint32_t m_teleportAttempts;
    };
}
