
#include "playerbot/playerbot.h"
#include "DuelTargetValue.h"

using namespace ai;

Unit* DuelTargetValue::Calculate()
{
#ifdef TORTOISEBOTS_VMANGOS_HOST
    return bot->m_duel ? bot->m_duel->opponent : nullptr;
#else
    if (!bot->m_duel || bot->m_duel->opponent.IsEmpty()) return nullptr;
    return ObjectAccessor::GetUnit(*bot, bot->m_duel->opponent);
#endif
}
