
#include "playerbot/GroupMembers.h"
#include "playerbot/playerbot.h"
#include "Stances.h"

#include "playerbot/ServerFacade.h"
#include "Arrow.h"

using namespace ai;

Unit* Stance::GetTarget()
{
    Unit *target = AI_VALUE(Unit*, GetTargetName());
    if (target) return target;

    ObjectGuid attackTarget = context->GetValue<ObjectGuid>("attack target")->Get();
    if (attackTarget) ai->GetUnit(attackTarget);

    return NULL;
}

WorldLocation Stance::GetLocation()
{
    Unit* target = GetTarget();
    if (!target)
        return Formation::NullLocation;

    return GetLocationInternal();
}

WorldLocation Stance::GetNearLocation(float angle, float distance)
{
    Unit* target = GetTarget();

    float x = target->getPositionX() + cos(angle) * distance,
         y = target->getPositionY()+ sin(angle) * distance,
         z = target->getPositionZ();

    if (bot->IsWithinLOS(x, y, z + bot->GetCollisionHeight(), true))
        return WorldLocation(bot->GetMapId(), x, y, z);

    return Formation::NullLocation;
}

WorldLocation MoveStance::GetLocationInternal()
{
    Unit* target = GetTarget();
    float distance = std::max(sPlayerbotAIConfig.meleeDistance, target->GetObjectBoundingRadius());

    float angle = GetAngle();
    return GetNearLocation(angle, distance);
}

namespace ai
{
    class NearStance : public MoveStance
    {
    public:
        NearStance(PlayerbotAI* ai) : MoveStance(ai, "near") {}

        virtual float GetAngle() override
        {
            Unit* target = GetTarget();

#ifdef MANGOS
            if (target->GetVictim() && target->GetVictim()->getObjectGuid() == bot->getObjectGuid())
                return target->getOrientation();
#endif
#ifdef CMANGOS
            if (target->GetVictim() && target->GetVictim()->getObjectGuid() == bot->getObjectGuid())
                return target->getOrientation();
#endif

            if (ai->HasStrategy("behind", BotState::BOT_STATE_COMBAT))
            {
                Unit* target = GetTarget();
                Group* group = bot->GetGroup();
                int index = 0, count = 0;
                if (group)
                {
                    for (Player* member : LiveGroupMembers(group))
                    {
                        if (!ai->IsSafe(member))
                            continue;

                        if (member == bot) index = count;
                        if (member && !ai->IsRanged(member) && !ai->IsTank(member)) count++;
                    }
                }

                float angle = target->getOrientation() + M_PI;
                if (count <= 1) return angle;

                float increment = (M_PI / 2) / (count - 1);
                return round((angle + index * increment - M_PI / 4) * 10.0f) / 10.0f;
            }

            float angle = GetFollowAngle() + target->getOrientation();

            Player* master = GetMaster();
            if (master)
                angle -= master->getOrientation();

            return angle;
        }
    };

    class TankStance : public MoveStance
    {
    public:
        TankStance(PlayerbotAI* ai) : MoveStance(ai, "tank") {}

        virtual float GetAngle() override
        {
            Unit* target = GetTarget();
            return target->getOrientation();
        }
    };

    class TurnBackStance : public MoveStance
    {
    public:
        TurnBackStance(PlayerbotAI* ai) : MoveStance(ai, "turnback") {}

        virtual float GetAngle() override
        {
            Unit* target = GetTarget();
            if (target && target->GetTypeId() != TYPEID_PLAYER && target->GetVictim() &&
                target->GetVictim()->getObjectGuid() == bot->getObjectGuid())
            {
                return target->getOrientation();
            }

            Group* group = bot->GetGroup();
            int count = 0;
            float centerX = 0.0f;
            float centerY = 0.0f;
            if (group)
            {
                for (Player* member : LiveGroupMembers(group))
                {
                    if (member && ai->IsSafe(member) && member != bot && ai->IsRanged(member))
                    {
                        centerX += member->GetPositionX();
                        centerY += member->GetPositionY();
                        count++;
                    }
                }
            }

            if (!count) return target->getOrientation();
            centerX /= count;
            centerY /= count;
            float centroidAngle = target->GetAngle(centerX, centerY);
            return round(centroidAngle * 10.0f) / 10.0f + M_PI;
        }
    };

    class BehindStance : public MoveStance
    {
    public:
        BehindStance(PlayerbotAI* ai) : MoveStance(ai, "behind") {}

        virtual float GetAngle() override
        {
            Unit* target = GetTarget();
            if (target && target->GetTypeId() != TYPEID_PLAYER && target->GetVictim() &&
                target->GetVictim()->getObjectGuid() == bot->getObjectGuid())
            {
                return target->getOrientation();
            }

            Group* group = bot->GetGroup();
            int index = 0, count = 0;
            if (group)
            {
                for (Player* member : LiveGroupMembers(group))
                {
                    if (!ai->IsSafe(member))
                        continue;
                    if (member == bot) index = count;
                    if (member && !ai->IsRanged(member) && !ai->IsTank(member)) count++;
                }
            }

            float angle = target->getOrientation() + M_PI;
            if (count <= 1) return angle;

            float increment = (M_PI / 2) / (count - 1);
            return round((angle + index * increment - M_PI / 4) * 10.0f) / 10.0f;
        }
    };

    class AutoStance : public MoveStance
    {
    public:
        AutoStance(PlayerbotAI* ai) : MoveStance(ai, "auto") {}

        virtual float GetAngle() override
        {
            if (ai->IsTank(bot))
            {
                TankStance stance(ai);
                return stance.GetAngle();
            }

            if (ai->IsHeal(bot) || ai->IsRanged(bot))
            {
                NearStance stance(ai);
                return stance.GetAngle();
            }

            BehindStance stance(ai);
            return stance.GetAngle();
        }
    };
};

StanceValue::StanceValue(PlayerbotAI* ai) : ManualSetValue<Stance*>(ai, new AutoStance(ai), "stance")
{
}

void StanceValue::Reset()
{
    if (value) delete value;
    value = new AutoStance(ai);
}

std::string StanceValue::Save()
{
    return value ? value->GetName() : "?";
}

bool StanceValue::Load(std::string name)
{
    if (name == "auto" || name == "default")
    {
        if (value) delete value;
        value = new AutoStance(ai);
    }
    else if (name == "behind")
    {
        if (value) delete value;
        value = new BehindStance(ai);
    }
    else if (name == "near")
    {
        if (value) delete value;
        value = new NearStance(ai);
    }
    else if (name == "tank")
    {
        if (value) delete value;
        value = new TankStance(ai);
    }
    else if (name == "turnback" || name == "turn")
    {
        if (value) delete value;
        value = new TurnBackStance(ai);
    }
    else return false;

    return true;
}

bool SetStanceAction::Execute(Event& event)
{
    std::string stance = event.GetParam();
    Player* requester = event.GetOwner() ? event.GetOwner() : GetMaster();

    StanceValue* value = (StanceValue*)context->GetValue<Stance*>("stance");
    if (stance == "?" || stance.empty())
    {
        std::ostringstream str; str << "Stance: |cff00ff00" << value->Get()->GetName();
        ai->TellPlayer(requester, str);
        return true;
    }

    if (stance == "show")
    {
        WorldLocation loc = value->Get()->GetLocation();
        if (!Formation::IsNullLocation(loc))
            ai->Ping(loc.x, loc.y);

        return true;
    }

    if (!value->Load(stance))
    {
        std::ostringstream str; str << "Invalid stance: |cffff0000" << stance;
        ai->TellPlayer(requester, str);
        ai->TellPlayer(requester, "Please set to any of: |cffffffffauto (default), near, tank, turnback, behind");
        return false;
    }

    std::ostringstream str; str << "Stance set to: " << stance;
    ai->TellPlayer(requester, str);
    return true;
}
