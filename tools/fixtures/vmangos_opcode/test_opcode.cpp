#include "../../../host/BotOpcode.h"

#include <cassert>

int main()
{
    WorldSession session;
    WorldPacket raw{41};
    TortoiseBots::HandleBotOpcode(&session, &WorldSession::Accept, raw);
    assert(raw.reads == 0 && session.seen == 41);

    WorldPacket synthesized{42};
    assert(TortoiseBots::HandleBotOpcode(&session, &WorldSession::AcceptTyped, synthesized));
    assert(synthesized.reads == 1 && session.seen == 42);

    TortoiseBots::AcknowledgeBotWorldport(&session);
#ifdef TORTOISEBOTS_VMANGOS_HOST
    assert(session.seen == 1);
#else
    assert(session.seen == 2);
#endif
}
