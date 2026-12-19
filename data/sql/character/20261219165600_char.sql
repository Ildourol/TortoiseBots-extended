-- VMaNGOS-compatible replacement for skipped 20260916090000_char.sql.
--
-- Remove hunter pet training spells accidentally learned by non-hunter bots.
-- Unlike the original host cleanup, this is scoped to characters managed by
-- TortoiseBots so a real player character is never touched.

DELETE cs
FROM `character_spell` cs
JOIN `characters` c ON c.guid = cs.guid
WHERE cs.spell IN (6666, 6667)
  AND c.class <> 3
  AND (
    c.account IN (SELECT account_id FROM `tortoise_bots_pool_account`)
    OR c.guid IN (SELECT character_guid FROM `tortoise_bots_owned_character`)
    OR c.guid IN (SELECT bot_guid FROM `tortoise_bots_claimed`)
    OR c.guid IN (SELECT character_guid FROM `tortoise_bots_hire`)
    OR c.guid IN (SELECT guid FROM `tortoise_bots_ahbot_seller`)
  );
