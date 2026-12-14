#pragma once

// Column names of core tables that differ between the TortoiseWoW and the
// VMaNGOS schema, for raw SQL the module writes. Used by string literal
// concatenation: "WHERE `" TB_COL_GUILD_ID "` = '%u'".

#ifdef TORTOISEBOTS_VMANGOS_HOST
// A deleted character keeps its row with deleted_time set (and account 0).
#define TB_COL_CHAR_DELETED "deleted_time"
#define TB_COL_GUILD_ID "guild_id"
#define TB_COL_GUILD_LEADER "leader_guid"
#define TB_COL_PETITION_PLAYER "player_guid"
#define TB_COL_PETITION_GUID "petition_guid"
#define TB_COL_PET_OWNER "owner_guid"
#define TB_COL_INV_ITEM "item_guid"
#define TB_COL_INV_ITEM_ENTRY "item_id"
#define TB_COL_MAIL_RECEIVER "receiver_guid"
#define TB_COL_MAIL_ITEM_TEXT "item_text_id"
#define TB_COL_AUCTION_BUYER "buyer_guid"
#define TB_COL_AUCTION_BID "last_bid"
// Turtle's content phase as the world DB converter stored it: phase
// 0/1/2/3/4 became patch 0/4/7/9/10.
#define TB_SQL_PHASE_OF_PATCH(column) \
    "CASE WHEN " column " >= 10 THEN 4 WHEN " column " >= 9 THEN 3 WHEN " column " >= 7 THEN 2 " \
    "WHEN " column " >= 4 THEN 1 ELSE 0 END"
#define TB_SQL_TELEPORT_PHASE TB_SQL_PHASE_OF_PATCH("patch")
#define TB_SQL_EVENT_PHASE TB_SQL_PHASE_OF_PATCH("patch_min")
#else
#define TB_COL_CHAR_DELETED "deleteDate"
#define TB_COL_GUILD_ID "guildid"
#define TB_COL_GUILD_LEADER "leaderguid"
#define TB_COL_PETITION_PLAYER "playerguid"
#define TB_COL_PETITION_GUID "petitionguid"
#define TB_COL_PET_OWNER "owner"
#define TB_COL_INV_ITEM "item"
#define TB_COL_INV_ITEM_ENTRY "item_template"
#define TB_COL_MAIL_RECEIVER "receiver"
#define TB_COL_MAIL_ITEM_TEXT "itemTextId"
#define TB_COL_AUCTION_BUYER "buyguid"
#define TB_COL_AUCTION_BID "lastbid"
#define TB_SQL_TELEPORT_PHASE "required_phase"
#define TB_SQL_EVENT_PHASE "required_phase"
#endif
