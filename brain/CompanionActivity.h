#pragma once

#include <cstdint>
#include <string_view>

class PlayerbotAI;
class Player;
class Unit;

namespace TortoiseBots::Brain
{
enum class CompanionRecoveryResource : uint8_t
{
    None,
    Health,
    Mana
};

enum class CompanionTravelGoal : uint8_t
{
    None,
    Explore,
    Grind,
    Repair,
    Vendor,
    Mine,
    Herb,
    Fish
};

enum class CompanionTravelPhase : uint8_t
{
    Idle,
    ChoosingDestination,
    Moving,
    Working,
    WorkingRepair,
    WorkingVendor,
    NativeBusy
};

enum class CompanionRequirement : uint8_t
{
    None,
    QuestTravel,
    QuestId,
    Mining,
    Herbalism,
    Fishing,
    FishingSpot,
    OwnerParty,
    EncounterTactics,
    PartyCure,
    RepairBudget,
    JunkSale,
    EngagedHostile,
    InterruptibleHostile
};

struct CompanionCast
{
    uint32_t spellId = 0;
    uint64_t deadlineMs = 0;
};

struct CompanionCommandArguments
{
    uint32_t questId = 0;
    uint32_t repairCapCopper = 0;
    uint64_t junkItemGuid = 0;
    uint64_t targetGuid = 0;
    CompanionCast cast;
};

struct CompanionActivity
{
    std::string_view id;
    std::string_view nativeAction;
    uint8_t minimumAutonomy;
    bool requiresFreeRoam;
    bool allowedInCombat;
    bool mayMove;
    bool requiresCombat = false;
    CompanionRequirement requirement = CompanionRequirement::None;
    CompanionTravelGoal travelGoal = CompanionTravelGoal::None;
};

inline constexpr CompanionActivity CompanionActivities[] = {
    {"recover", "food", 1, false, false, false},
    {"eat", "food", 1, false, false, false},
    {"drink", "drink", 1, false, false, false},
    {"bandage", "use bandage", 1, false, false, false},
    {"healthstone", "healthstone", 1, false, true, false},
    {"healing_potion", "healing potion", 1, false, true, false},
    {"mana_potion", "mana potion", 1, false, true, false},
    {"loot", "loot", 1, false, false, false},
    {"follow_owner", "follow", 1, false, true, true},
    {"leave_hazard", "flee from area", 1, false, true, true},
    {"assist_combat", "dps assist", 2, false, true, true, true},
    {"engage_hostile", "companion engage hostile", 2, false, true, true, true, CompanionRequirement::EngagedHostile},
    {"interrupt_hostile", "companion interrupt hostile", 2, false, true, false, true, CompanionRequirement::InterruptibleHostile},
    {"interrupt_encounter", "boss tactics interrupt", 2, false, true, false, true, CompanionRequirement::EncounterTactics},
    {"cleanse_party_member", "dispel magic on party", 2, false, true, false, false, CompanionRequirement::PartyCure},
    {"quest_start", "rpg start quest", 2, false, false, false},
    {"quest_turn_in", "rpg end quest", 2, false, false, false},
    {"quest_travel", "request quest travel target", 2, true, false, false, false, CompanionRequirement::QuestTravel},
    {"quest_pursue", "request quest travel target", 2, true, false, false, false, CompanionRequirement::QuestId},
    {"travel_select", "choose travel target", 2, true, false, false},
    {"travel_continue", "move to travel target", 2, true, false, true},
    {"discover_flight_path", "rpg discover", 2, false, false, false},
    {"gather_nearby", "add gathering loot", 2, true, false, false},
    {"mining_travel", "request travel target", 2, true, false, false, false, CompanionRequirement::Mining, CompanionTravelGoal::Mine},
    {"herbalism_travel", "request travel target", 2, true, false, false, false, CompanionRequirement::Herbalism, CompanionTravelGoal::Herb},
    {"fishing_travel", "request travel target", 2, true, false, false, false, CompanionRequirement::Fishing, CompanionTravelGoal::Fish},
    {"approach_fishing_spot", "move to fish::travel", 2, true, false, true, false, CompanionRequirement::FishingSpot},
    {"cast_fishing_line", "fish::travel", 2, true, false, false, false, CompanionRequirement::FishingSpot},
    {"loot_fishing_bobber", "use fishing bobber", 2, true, false, false, false, CompanionRequirement::Fishing},
    {"loot_approach", "move to loot", 2, true, false, true},
    {"loot_open", "open loot", 2, false, false, false},
    {"social_emote", "rpg emote", 2, false, false, false},
    {"rest", "rpg stay", 2, false, false, false},
    {"explore", "request travel target", 3, true, false, false, false, CompanionRequirement::None, CompanionTravelGoal::Explore},
    {"grind_travel", "request travel target", 3, true, false, false, false, CompanionRequirement::None, CompanionTravelGoal::Grind},
    {"repair_travel", "request travel target", 3, true, false, false, false, CompanionRequirement::None, CompanionTravelGoal::Repair},
    {"vendor_travel", "request travel target", 3, true, false, false, false, CompanionRequirement::None, CompanionTravelGoal::Vendor},
    {"join_owner_party", "lfg", 3, false, false, false, false, CompanionRequirement::OwnerParty},
    {"repair_equipped_here", "repair", 1, false, false, false, false, CompanionRequirement::RepairBudget},
    {"sell_junk_here", "sell", 2, false, false, false, false, CompanionRequirement::JunkSale},
    {"stay", "stay", 1, false, false, false},
    {"stop_follow", "stop follow", 1, false, false, false},
    {"guard_position", "guard", 1, false, true, true},
    {"flee_to_owner", "flee to master", 1, false, true, true},
    {"return_to_stay", "return to stay position", 1, false, false, true},
    {"unstuck", "unstuck", 1, false, false, true},
    {"sit_rest", "sit", 1, false, false, false},
    {"use_consumable", "use consumable", 1, false, false, false},
    {"avoid_aoe", "avoid aoe", 1, false, true, true, true},
    {"interrupt_self", "interrupt current spell", 1, false, true, false, true},
    {"attack_rti", "attack rti target", 2, false, true, true, true},
    {"dps_aoe", "dps aoe", 2, false, true, false, true},
    {"end_pull", "end pull", 2, false, true, false, true},
    {"dispel_encounter", "boss tactics dispel sweep", 2, false, true, false, true, CompanionRequirement::EncounterTactics},
    {"hearthstone", "hearthstone", 2, true, false, true},
    {"mount_up", "mount", 2, false, false, false},
    {"update_gear", "update gear", 2, false, false, false},
    {"craft_item", "craft random item", 2, false, false, false},
    {"greet_nearby", "greet", 2, false, false, false},
};

inline constexpr CompanionActivity const* FindCompanionActivity(std::string_view id) noexcept
{
    for (auto const& activity : CompanionActivities)
        if (activity.id == id)
            return &activity;
    return nullptr;
}

bool MeetsCompanionRequirement(Player& bot, Player const& owner, CompanionRequirement requirement);
CompanionTravelPhase GetCompanionTravelPhase(Player& bot);
bool IsCompanionServiceVisit(Player& bot);
void CancelCompanionTravel(Player& bot);
bool IsCompanionQuestAvailable(Player const& bot, uint32_t questId);
bool CanEngageCompanionHostile(Player const& bot, Player const& owner, Unit const& target);
CompanionCast ReadCompanionInterruptibleCast(Unit const& target);
bool ExecuteCompanionActivity(PlayerbotAI& ai, std::string_view id, CompanionCommandArguments const& arguments);
CompanionRecoveryResource GetCompanionRecoveryResource(Player const& bot, std::string_view id);
}
