#include "botpch.h"
#include "CompanionActivity.h"
#include "Group/Group.h"
#include "QuestDef.h"
#include "Spells/Spell.h"
#include "playerbot/PlayerbotAI.h"
#include "playerbot/TravelMgr.h"
#include "playerbot/strategy/AiObjectContext.h"
#include "playerbot/strategy/Event.h"
#include "playerbot/strategy/Trigger.h"
#include "runtime/HireLifecycle.h"
#include <chrono>
#include <initializer_list>

namespace TortoiseBots::Brain
{
namespace
{
ai::TravelDestinationPurpose GetTravelPurpose(CompanionTravelGoal goal)
{
    using Purpose = ai::TravelDestinationPurpose;
    switch (goal)
    {
        case CompanionTravelGoal::Explore: return Purpose::Explore;
        case CompanionTravelGoal::Grind: return Purpose::Grind;
        case CompanionTravelGoal::Repair: return Purpose::Repair;
        case CompanionTravelGoal::Vendor: return Purpose::Vendor;
        case CompanionTravelGoal::Mine: return Purpose::GatherMining;
        case CompanionTravelGoal::Herb: return Purpose::GatherHerbalism;
        case CompanionTravelGoal::Fish: return Purpose::GatherFishing;
        case CompanionTravelGoal::None: return Purpose::None;
    }
    return Purpose::None;
}

struct PartyCure
{
    uint8 playerClass;
    char const* trigger;
    char const* action;
};

constexpr PartyCure PartyCures[] = {
    {CLASS_PRIEST, "dispel magic on party", "dispel magic on party"},
    {CLASS_PRIEST, "party member cure disease", "cure disease on party"},
    {CLASS_PALADIN, "cleanse party member cure magic", "cleanse magic on party"},
    {CLASS_PALADIN, "cleanse party member cure disease", "cleanse disease on party"},
    {CLASS_PALADIN, "cleanse party member cure poison", "cleanse poison on party"},
    {CLASS_SHAMAN, "party member cure disease", "cure disease on party"},
    {CLASS_SHAMAN, "party member cure poison", "cure poison on party"},
    {CLASS_DRUID, "party member remove curse", "remove curse on party"},
    {CLASS_DRUID, "party member cure poison", "abolish poison on party"},
    {CLASS_MAGE, "remove curse on party", "remove lesser curse on party"},
};

char const* SelectPartyCure(PlayerbotAI& botAI, uint8 playerClass)
{
    auto* context = botAI.GetAiObjectContext();
    if (!context)
        return nullptr;
    for (auto const& cure : PartyCures)
    {
        if (cure.playerClass != playerClass)
            continue;
        auto* trigger = context->GetTrigger(cure.trigger);
        if (trigger && trigger->IsActive())
            return cure.action;
    }
    return nullptr;
}

ai::AiObjectContext* GetCompanionAiContext(Player& bot)
{
    PlayerbotAI* botAI = PlayerbotAIStorage::Instance().GetAI(&bot);
    return botAI ? botAI->GetAiObjectContext() : nullptr;
}

ai::TravelTarget* GetCompanionTravelTarget(ai::AiObjectContext* context)
{
    auto* value = context ? context->GetValue<ai::TravelTarget*>("travel target") : nullptr;
    return value ? value->Get() : nullptr;
}
}

bool MeetsCompanionRequirement(Player& bot, Player const& owner, CompanionRequirement requirement)
{
    switch (requirement)
    {
        case CompanionRequirement::Mining: return bot.HasSkill(SKILL_MINING);
        case CompanionRequirement::Herbalism: return bot.HasSkill(SKILL_HERBALISM);
        case CompanionRequirement::Fishing: return bot.HasSkill(SKILL_FISHING);
        case CompanionRequirement::FishingSpot:
        {
            PlayerbotAI* botAI = PlayerbotAIStorage::Instance().GetAI(&bot);
            if (!botAI || !bot.HasSkill(SKILL_FISHING))
                return false;
            auto* context = botAI->GetAiObjectContext();
            if (!context)
                return false;
            auto* working = context->GetValue<bool>("travel target working");
            auto* leaderTarget = context->GetValue<ai::TravelTarget*>("leader travel target");
            if (!working || !working->Get() || !leaderTarget)
                return false;
            auto const* target = leaderTarget->Get();
            return target && target->GetDestination() &&
                target->GetDestination()->GetPurpose() == ai::TravelDestinationPurpose::GatherFishing;
        }
        case CompanionRequirement::OwnerParty:
        {
            Group const* group = owner.GetGroup();
            return group && !group->IsRaidGroup() && !group->IsFull() && group->IsLeader(owner.GetObjectGuid()) &&
                !bot.GetGroup() && !bot.GetGroupInvite() && bot.GetMap() == owner.GetMap() &&
                !bot.IsInCombat() && !owner.IsInCombat() &&
                !bot.InBattleGround() && !owner.InBattleGround() &&
                !bot.InBattleGroundQueue() && !owner.InBattleGroundQueue();
        }
        case CompanionRequirement::QuestTravel:
        case CompanionRequirement::QuestId:
        {
            PlayerbotAI* botAI = PlayerbotAIStorage::Instance().GetAI(&bot);
            return botAI && !HireLifecycle::Instance().IsHired(bot.GetObjectGuid()) &&
                botAI->HasStrategy("travel", BotState::BOT_STATE_NON_COMBAT) &&
                botAI->HasStrategy("rpg quest", BotState::BOT_STATE_NON_COMBAT);
        }
        case CompanionRequirement::EncounterTactics:
        {
            PlayerbotAI* botAI = PlayerbotAIStorage::Instance().GetAI(&bot);
            return botAI && bot.IsInCombat() && botAI->HasStrategy("boss tactics", BotState::BOT_STATE_COMBAT);
        }
        case CompanionRequirement::PartyCure:
            return bot.GetGroup() && (bot.GetClass() == CLASS_PRIEST || bot.GetClass() == CLASS_PALADIN ||
                bot.GetClass() == CLASS_SHAMAN || bot.GetClass() == CLASS_DRUID || bot.GetClass() == CLASS_MAGE);
        case CompanionRequirement::EngagedHostile:
        case CompanionRequirement::InterruptibleHostile:
            return bot.IsInCombat() || owner.IsInCombat();
        case CompanionRequirement::RepairBudget:
        case CompanionRequirement::JunkSale:
            return !bot.IsInCombat() && !bot.GetTradeData();
        case CompanionRequirement::None:
            return true;
    }
    return false;
}

bool IsCompanionQuestAvailable(Player const& bot, uint32_t questId)
{
    if (!questId || bot.GetQuestRewardStatus(questId))
        return false;
    Quest const* quest = sObjectMgr.GetQuestTemplate(questId);
    if (!quest)
        return false;
    QuestStatus const status = bot.GetQuestStatus(questId);
    return status == QUEST_STATUS_INCOMPLETE ||
        (status == QUEST_STATUS_COMPLETE && quest->GetRewChoiceItemsCount() <= 1);
}

bool CanEngageCompanionHostile(Player const& bot, Player const& owner, Unit const& target)
{
    if (!bot.IsAlive() || !bot.IsInWorld() || !owner.IsInWorld() || !target.IsInWorld() ||
        !target.IsCreature() || !target.IsAlive() || !target.IsInCombat() || target.GetMap() != bot.GetMap() ||
        owner.GetMap() != bot.GetMap() || target.GetCharmerOrOwnerPlayerOrPlayerItself() ||
        !bot.IsValidAttackTarget(&target) || bot.IsFriendlyTo(&target) ||
        !bot.IsWithinDistInMap(&target, 45.0f) || !bot.IsWithinLOSInMap(&target))
        return false;

    if (bot.GetVictim() == &target || owner.GetVictim() == &target)
        return true;
    Unit const* victim = target.GetVictim();
    Player const* combatant = victim ? victim->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    return combatant && (combatant == &bot || owner.IsInSameRaidWith(combatant));
}

CompanionCast ReadCompanionInterruptibleCast(Unit const& target)
{
    if (!target.IsAlive())
        return {};
    for (CurrentSpellTypes slot : {CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL})
    {
        Spell const* spell = target.GetCurrentSpell(slot);
        SpellEntry const* info = spell ? spell->m_spellInfo : nullptr;
        if (!info || info->PreventionType != SPELL_PREVENTION_TYPE_SILENCE ||
            (spell->getState() != SPELL_STATE_CASTING &&
             !(spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0)))
            continue;
        bool const interruptible = slot == CURRENT_GENERIC_SPELL
            ? spell->GetCastTime() > 0 && info->HasSpellInterruptFlag(SPELL_INTERRUPT_FLAG_DAMAGE_PUSHBACK)
            : info->HasChannelInterruptFlag(AURA_INTERRUPT_ACTION_CANCELS);
        if (!interruptible || !spell->GetCastedTime())
            continue;
        uint64_t const now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        return {info->Id, now + spell->GetCastedTime()};
    }
    return {};
}

CompanionTravelPhase GetCompanionTravelPhase(Player& bot)
{
    auto* context = GetCompanionAiContext(bot);
    auto const* target = GetCompanionTravelTarget(context);
    if (!target)
        return CompanionTravelPhase::Idle;

    switch (target->GetStatus())
    {
        case ai::TravelStatus::TRAVEL_STATUS_PREPARE:
        {
            auto* source = context->GetValue<std::string>("manual string", "future travel condition");
            return source && source->Get() == "companion" ? CompanionTravelPhase::ChoosingDestination :
                                                           CompanionTravelPhase::NativeBusy;
        }
        case ai::TravelStatus::TRAVEL_STATUS_TRAVEL: return CompanionTravelPhase::Moving;
        case ai::TravelStatus::TRAVEL_STATUS_WORK:
            if (target->IsCompanionJourney() && target->GetDestination())
            {
                if (target->GetDestination()->GetPurpose() == ai::TravelDestinationPurpose::Repair)
                    return CompanionTravelPhase::WorkingRepair;
                if (target->GetDestination()->GetPurpose() == ai::TravelDestinationPurpose::Vendor)
                    return CompanionTravelPhase::WorkingVendor;
            }
            return CompanionTravelPhase::Working;
        case ai::TravelStatus::TRAVEL_STATUS_NONE:
        case ai::TravelStatus::TRAVEL_STATUS_EXPIRED: return CompanionTravelPhase::Idle;
        default: return CompanionTravelPhase::NativeBusy;
    }
}

void CancelCompanionTravel(Player& bot)
{
    auto* context = GetCompanionAiContext(bot);
    auto* target = GetCompanionTravelTarget(context);
    if (!target)
        return;
    if (target->GetStatus() == ai::TravelStatus::TRAVEL_STATUS_PREPARE)
    {
        auto* source = context->GetValue<std::string>("manual string", "future travel condition");
        if (source && source->Get() == "companion")
        {
            source->Set("companion cancelled");
            target->SetCompanionJourney(false);
            target->SetStatus(ai::TravelStatus::TRAVEL_STATUS_EXPIRED);
        }
    }
    else if (target->IsCompanionJourney())
    {
        target->SetCompanionJourney(false);
        target->SetStatus(ai::TravelStatus::TRAVEL_STATUS_EXPIRED);
    }
}

bool IsCompanionServiceVisit(Player& bot)
{
    auto const* target = GetCompanionTravelTarget(GetCompanionAiContext(bot));
    if (!target || !target->IsCompanionJourney() || !target->GetDestination() ||
        target->GetStatus() == ai::TravelStatus::TRAVEL_STATUS_EXPIRED ||
        target->GetStatus() == ai::TravelStatus::TRAVEL_STATUS_NONE)
        return false;
    auto const purpose = target->GetDestination()->GetPurpose();
    return purpose == ai::TravelDestinationPurpose::Repair || purpose == ai::TravelDestinationPurpose::Vendor;
}

CompanionRecoveryResource GetCompanionRecoveryResource(Player const& bot, std::string_view id)
{
    if (id == "recover")
    {
        return bot.GetHealthPercent() >= 65.0f && bot.GetPowerType() == POWER_MANA &&
            bot.GetPowerPercent(POWER_MANA) < 70.0f
            ? CompanionRecoveryResource::Mana
            : CompanionRecoveryResource::Health;
    }
    if (id == "drink" || id == "mana_potion")
        return CompanionRecoveryResource::Mana;
    if (id == "eat" || id == "bandage" || id == "healthstone" || id == "healing_potion")
        return CompanionRecoveryResource::Health;
    return CompanionRecoveryResource::None;
}

bool ExecuteCompanionActivity(PlayerbotAI& botAI, std::string_view id, CompanionCommandArguments const& arguments)
{
    auto const* activity = FindCompanionActivity(id);
    Player* bot = botAI.GetBot();
    Player* owner = botAI.GetLiveMaster();
    if (!activity || !bot || !owner || !MeetsCompanionRequirement(*bot, *owner, activity->requirement))
        return false;
    if ((id == "travel_select" && GetCompanionTravelPhase(*bot) != CompanionTravelPhase::ChoosingDestination) ||
        (id == "travel_continue" && GetCompanionTravelPhase(*bot) != CompanionTravelPhase::Moving))
        return false;

    std::string action(activity->nativeAction);
    std::string parameter;
    if (activity->requirement == CompanionRequirement::QuestId)
    {
        if (!IsCompanionQuestAvailable(*bot, arguments.questId))
            return false;
        parameter = std::to_string(arguments.questId);
    }
    else if (arguments.questId)
        return false;
    else if (activity->requirement == CompanionRequirement::RepairBudget)
    {
        if (!arguments.repairCapCopper)
            return false;
        parameter = std::to_string(arguments.repairCapCopper);
    }
    else if (activity->requirement == CompanionRequirement::JunkSale)
    {
        if (!arguments.junkItemGuid)
            return false;
        parameter = std::to_string(arguments.junkItemGuid);
    }
    else if (activity->requirement == CompanionRequirement::PartyCure)
    {
        char const* cure = SelectPartyCure(botAI, bot->GetClass());
        if (!cure)
            return false;
        action = cure;
    }
    else if (activity->requirement == CompanionRequirement::OwnerParty)
        parameter = "5";

    if (id == "recover")
    {
        if (GetCompanionRecoveryResource(*bot, id) == CompanionRecoveryResource::Mana)
            action = "drink";
    }
    else if (id == "assist_combat")
    {
        if (bot->GetMap() != owner->GetMap() ||
            (!bot->IsInCombat() && !owner->IsInCombat()) || PlayerbotAI::IsHeal(bot))
            return false;
        if (PlayerbotAI::IsTank(bot))
            action = "tank assist";
    }
    if (activity->travelGoal != CompanionTravelGoal::None)
        action += "::" + std::to_string(static_cast<uint32_t>(GetTravelPurpose(activity->travelGoal)));

    ai::Event event("companion", parameter, owner);
    if (activity->requirement == CompanionRequirement::EngagedHostile ||
        activity->requirement == CompanionRequirement::InterruptibleHostile)
    {
        if (!arguments.targetGuid)
            return false;
        event.GetPacket() << arguments.targetGuid << arguments.cast.spellId << arguments.cast.deadlineMs;
    }
    return botAI.DoSpecificAction(action, event, true);
}
}
