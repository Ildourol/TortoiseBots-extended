#pragma once

#include "Chat/ChannelMgr.h"
#include "Objects/Player.h"

namespace TortoiseBots
{
inline bool SayInBotChannel(Player& bot, std::string const& name, std::string const& text)
{
    ChannelMgr* manager = channelMgr(bot.GetTeam());
    if (!manager)
        return false;

#ifdef TORTOISEBOTS_VMANGOS_HOST
    Channel* channel = manager->GetJoinChannel(name);
#else
    Channel* channel = manager->GetOrCreateChannel(name);
#endif
    if (!channel)
        return false;

    ObjectGuid const guid = bot.GetObjectGuid();
#ifdef TORTOISEBOTS_VMANGOS_HOST
    channel->Join(guid, "");
    channel->Say(guid, text.c_str(), LANG_UNIVERSAL);
#else
    channel->Join(guid, "", false);
    channel->AsyncSay(guid, text.c_str(), LANG_UNIVERSAL);
#endif
    return true;
}
}
