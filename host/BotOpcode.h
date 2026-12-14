#pragma once

#include "WorldSession.h"

#include <type_traits>

namespace TortoiseBots
{
// Some callers inspect the result immediately (invite, trade, teleport).
// Preserve synchronous handling while using VMaNGOS's native packet decoder.
template <typename Packet, typename Result>
Result HandleBotOpcode(WorldSession* session, Result (WorldSession::*handler)(Packet&), WorldPacket& packet)
{
    using Payload = std::remove_const_t<Packet>;
    if constexpr (std::is_same_v<Payload, WorldPacket>)
        return (session->*handler)(packet);
    else
    {
        Payload decoded;
        decoded.ReadFromWorldPacket(packet);
        return (session->*handler)(decoded);
    }
}

inline void AcknowledgeBotWorldport(WorldSession* session)
{
#ifdef TORTOISEBOTS_VMANGOS_HOST
    session->HandleMoveWorldportAck();
#else
    session->HandleMoveWorldportAckOpcode();
#endif
}
}
