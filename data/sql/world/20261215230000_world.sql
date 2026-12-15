-- Assign default ranged weapon DPS weight (rgddps) to Warrior and Rogue specs
-- so ordinary bows, guns, and crossbows without bonus stats score above zero
-- during random-bot gear selection and ammo initialization.
--
-- Non-destructive & idempotent:
-- - Joins ai_playerbot_weightscales on (id, name, class) so rows are only
--   added when the expected target spec row exists.
-- - Uses WHERE NOT EXISTS against ai_playerbot_weightscale_data (which has no
--   unique key) so existing deployed/custom rgddps values are preserved and
--   re-running the migration inserts zero duplicate rows.

INSERT INTO `ai_playerbot_weightscale_data` (`id`, `field`, `val`)
SELECT ws.`id`, 'rgddps', defaults.`val`
FROM (
    SELECT 1 AS `id`, 'arms' AS `name`, 1 AS `class`, 7 AS `val`
    UNION ALL SELECT 2, 'fury', 1, 7
    UNION ALL SELECT 3, 'prot', 1, 7
    UNION ALL SELECT 10, 'assas', 4, 5
    UNION ALL SELECT 11, 'combat', 4, 5
    UNION ALL SELECT 12, 'subtle', 4, 5
) AS defaults
JOIN `ai_playerbot_weightscales` AS ws
  ON ws.`id` = defaults.`id`
 AND ws.`name` = defaults.`name`
 AND ws.`class` = defaults.`class`
WHERE NOT EXISTS (
    SELECT 1
    FROM `ai_playerbot_weightscale_data` AS existing
    WHERE existing.`id` = ws.`id`
      AND existing.`field` = 'rgddps'
);
