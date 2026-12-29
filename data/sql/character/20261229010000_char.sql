-- Persistent TortoiseSoul identity, state, memory, insight, goal, compiled
-- program, and daily budget tables for TortoiseBots.
--
-- Compatible with MariaDB and VMaNGOS module_migrations: idempotent table
-- creation, utf8mb4_unicode_ci collation, LONGTEXT storage for structured
-- payloads, and no cross-table constraints.

CREATE TABLE IF NOT EXISTS `tortoise_soul` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `character_guid` INT UNSIGNED NULL DEFAULT NULL,
  `name` VARCHAR(64) NOT NULL,
  `faction` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `persona_json` LONGTEXT NOT NULL,
  `primary_goal` VARCHAR(255) NOT NULL DEFAULT '',
  `is_playerbot` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `rp_intensity` TINYINT UNSIGNED NOT NULL DEFAULT 25,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uq_ts_character_guid` (`character_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `tortoise_soul_state` (
  `soul_id` BIGINT UNSIGNED NOT NULL,
  `life_arc` VARCHAR(32) NOT NULL DEFAULT 'leveler',
  `current_intent` VARCHAR(32) NOT NULL DEFAULT 'continue',
  `drives_json` LONGTEXT NOT NULL,
  `tactics_json` LONGTEXT NOT NULL,
  `map_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `zone_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `xp_locked` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`soul_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `tortoise_soul_memory` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `soul_id` BIGINT UNSIGNED NOT NULL,
  `peer_guid` INT UNSIGNED NOT NULL DEFAULT 0,
  `audience` VARCHAR(24) NOT NULL DEFAULT 'public',
  `speaker` VARCHAR(64) NOT NULL DEFAULT '',
  `content` TEXT NOT NULL,
  `importance` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_tsm_lookup` (`soul_id`, `peer_guid`, `audience`, `created_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `tortoise_soul_insight` (
  `soul_id` BIGINT UNSIGNED NOT NULL,
  `peer_guid` INT UNSIGNED NOT NULL,
  `insight_text` TEXT NOT NULL,
  `trust_level` TINYINT NOT NULL DEFAULT 0,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`soul_id`, `peer_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `tortoise_soul_goal` (
  `soul_id` BIGINT UNSIGNED NOT NULL,
  `goal_text` VARCHAR(255) NOT NULL DEFAULT '',
  `intent_kind` VARCHAR(32) NOT NULL DEFAULT 'continue',
  `intent_args` LONGTEXT NULL DEFAULT NULL,
  `goal_source` VARCHAR(32) NOT NULL DEFAULT 'local_drive',
  `last_checkin_at` TIMESTAMP NULL DEFAULT NULL,
  `last_interrupt` VARCHAR(64) NULL DEFAULT NULL,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`soul_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `tortoise_soul_program` (
  `soul_id` BIGINT UNSIGNED NOT NULL,
  `program_json` LONGTEXT NOT NULL,
  `compiled_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `trigger_reason` VARCHAR(64) NOT NULL DEFAULT 'local_drive',
  `model` VARCHAR(64) NOT NULL DEFAULT 'local_drive',
  PRIMARY KEY (`soul_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `tortoise_soul_budget_daily` (
  `budget_day` DATE NOT NULL,
  `budget_usd` DECIMAL(10,4) NOT NULL DEFAULT 0.0000,
  `reserved_usd` DECIMAL(10,4) NOT NULL DEFAULT 0.0000,
  `spent_usd` DECIMAL(10,4) NOT NULL DEFAULT 0.0000,
  `calls_completed` INT UNSIGNED NOT NULL DEFAULT 0,
  `input_tokens` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `output_tokens` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`budget_day`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
