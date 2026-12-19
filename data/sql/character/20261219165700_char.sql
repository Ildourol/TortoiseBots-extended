-- VMaNGOS-compatible replacement for skipped 20261108120000_char.sql.
--
-- The original host tracked module migrations by content hash in `migrations`
-- (Module, Hash), so changed or removed files left stale rows there. VMaNGOS
-- tracks TortoiseBots character migrations by source filename in
-- `characters.module_migrations` and keeps core migrations in
-- `characters.migrations`. This removes only stale TortoiseBots rows from
-- `module_migrations` whose file is no longer part of data/sql/character.
-- Core `migrations` rows are never touched.
--
-- On the current realm every registered TortoiseBots filename is still a
-- current file, so this migration is a no-op; it exists for old or manually
-- edited realms that still carry rows for removed or renamed files.

CREATE TABLE IF NOT EXISTS `module_migrations` (
  `module` varchar(128) NOT NULL,
  `filename` varchar(255) NOT NULL,
  `applied_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`module`, `filename`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `module_migrations`
WHERE `module` = 'TortoiseBots'
  AND `filename` NOT IN (
    '20260824090001_char.sql',
    '20260824090002_char.sql',
    '20260824090003_char.sql',
    '20260902090000_char.sql',
    '20260906090000_char.sql',
    '20260916090000_char.sql',
    '20260924120000_char.sql',
    '20260925140000_char.sql',
    '20260925190000_char.sql',
    '20260929100000_char.sql',
    '20261007120000_char.sql',
    '20261012140000_char.sql',
    '20261018120000_char.sql',
    '20261026120000_char.sql',
    '20261028120000_char.sql',
    '20261028230000_char.sql',
    '20261028233000_char.sql',
    '20261029120000_char.sql',
    '20261030120000_char.sql',
    '20261030180000_char.sql',
    '20261030200000_char.sql',
    '20261031081802_char.sql',
    '20261031120000_char.sql',
    '20261031130000_char.sql',
    '20261101090000_char.sql',
    '20261102150000_char.sql',
    '20261102180000_char.sql',
    '20261102190000_char.sql',
    '20261102200000_char.sql',
    '20261105150000_char.sql',
    '20261106090000_char.sql',
    '20261106100000_char.sql',
    '20261106110000_char.sql',
    '20261108120000_char.sql',
    '20261116160000_char.sql',
    '20261116160100_char.sql',
    '20261116170000_char.sql',
    '20261125120000_char.sql',
    '20261219165500_char.sql',
    '20261219165600_char.sql',
    '20261219165700_char.sql'
  );
