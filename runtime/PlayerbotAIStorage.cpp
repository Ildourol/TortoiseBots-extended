#include "PlayerbotAIStorage.h"
#include "ObjectGuid.h"
#include "Player.h"

PlayerbotAIStorage& PlayerbotAIStorage::Instance()
{
    static PlayerbotAIStorage instance;
    return instance;
}

void PlayerbotAIStorage::SetAI(Player* player, PlayerbotAI* ai)
{
    std::unique_lock<std::shared_mutex> lock(mutex_);
    if (!player) return;
    ObjectGuid guid = player->GetObjectGuid();
    if (ai)
    {
        byGuid_[guid] = ai;
        byPlayer_[player] = ai;
        guidByPlayer_[player] = guid;
    }
    else
    {
        byGuid_.erase(guid);
        byPlayer_.erase(player);
        guidByPlayer_.erase(player);
        // Issue #846: a later AI starts from the default gate (filters
        // nothing) until its first update publishes its own.
        chatGateByPlayer_.erase(player);
    }
}

void PlayerbotAIStorage::RemoveAI(Player* player)
{
    // PlayerbotAIAdapter can outlive Player during WorldSession logout. A raw
    // pointer remains a valid map key but must never be dereferenced here.
    std::unique_lock<std::shared_mutex> lock(mutex_);
    if (!player) return;
    auto playerIt = byPlayer_.find(player);
    if (playerIt == byPlayer_.end()) return;
    byPlayer_.erase(playerIt);
    auto guidIt = guidByPlayer_.find(player);
    if (guidIt != guidByPlayer_.end())
    {
        byGuid_.erase(guidIt->second);
        guidByPlayer_.erase(guidIt);
    }
    chatGateByPlayer_.erase(player);
}

PlayerbotAI* PlayerbotAIStorage::GetAI(Player* player) const
{
    std::shared_lock<std::shared_mutex> lock(mutex_);
    if (!player) return nullptr;
    auto it = byPlayer_.find(player);
    if (it != byPlayer_.end()) return it->second;
    // No guid fallback here. SetAI/RemoveAI are the only writers and keep
    // byGuid_ and byPlayer_ in lockstep, so a byPlayer_ miss implies a byGuid_
    // miss - the fallback could never return a hit. Its only observable effect
    // was dereferencing `player`: when a command scope carries a Player* whose
    // object was destroyed (bot relogin window), that dereference crashed the
    // server (issue #225). Pointer comparison never dereferences.
    return nullptr;
}

PlayerbotAI* PlayerbotAIStorage::GetAI(ObjectGuid guid) const
{
    std::shared_lock<std::shared_mutex> lock(mutex_);
    auto it = byGuid_.find(guid);
    return it != byGuid_.end() ? it->second : nullptr;
}

bool PlayerbotAIStorage::GetBotGuid(Player const* player, ObjectGuid& guid, TortoiseBots::BotChatGate* gate) const
{
    std::shared_lock<std::shared_mutex> lock(mutex_);
    auto it = guidByPlayer_.find(player);
    if (it == guidByPlayer_.end())
        return false;
    guid = it->second;
    if (gate)
    {
        auto gateIt = chatGateByPlayer_.find(player);
        *gate = gateIt != chatGateByPlayer_.end() ? gateIt->second : TortoiseBots::BotChatGate();
    }
    return true;
}

void PlayerbotAIStorage::SetBotChatGate(Player const* player, TortoiseBots::BotChatGate const& gate)
{
    std::unique_lock<std::shared_mutex> lock(mutex_);
    if (guidByPlayer_.find(player) != guidByPlayer_.end())
        chatGateByPlayer_[player] = gate;
}

void PlayerbotAIStorage::SetPlayerForcedRole(ObjectGuid guid, uint8 role)
{
    std::unique_lock<std::shared_mutex> lock(mutex_);
    if (role == 0)
        playerForcedRoles_.erase(guid);
    else
        playerForcedRoles_[guid] = role;
}

uint8 PlayerbotAIStorage::GetPlayerForcedRole(ObjectGuid guid) const
{
    std::shared_lock<std::shared_mutex> lock(mutex_);
    auto it = playerForcedRoles_.find(guid);
    return it != playerForcedRoles_.end() ? it->second : 0;
}

void PlayerbotAIStorage::ClearPlayerForcedRole(ObjectGuid guid)
{
    std::unique_lock<std::shared_mutex> lock(mutex_);
    playerForcedRoles_.erase(guid);
}
