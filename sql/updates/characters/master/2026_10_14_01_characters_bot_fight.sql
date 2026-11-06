--
-- Player bots (local/out-of-tree), roadmap item 512: fight recording for the daring learner (item 513).
-- One bot_fight row per combat enter -> leave of a bot; bot_fight_event holds only the moments
-- (start/join/leave/retreat/death/end), each with the bot's hp/power/pressure, its rotation spells
-- ready vs on cooldown, and the combatant the event is about. Written asynchronously by BotFightMgr
-- (gated by Bot.Daring.Record, default 1). No per-tick sampling.
--
CREATE TABLE IF NOT EXISTS `bot_fight` (
  `id` bigint unsigned NOT NULL,
  `guid` bigint unsigned NOT NULL,
  `level` tinyint unsigned NOT NULL DEFAULT 0,
  `spec` int unsigned NOT NULL DEFAULT 0,
  `map` int unsigned NOT NULL DEFAULT 0,
  `quest_id` int unsigned NOT NULL DEFAULT 0,
  `started_at` datetime NOT NULL,
  `duration_ms` int unsigned NOT NULL DEFAULT 0,
  `outcome` enum('won','died','retreated','retreat_died','evaded') NOT NULL,
  `peak_pressure` float NOT NULL DEFAULT 0,
  `peak_bucket` tinyint unsigned DEFAULT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_guid_started` (`guid`,`started_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `bot_fight_event` (
  `fight_id` bigint unsigned NOT NULL,
  `seq` smallint unsigned NOT NULL,
  `t_ms` int unsigned NOT NULL,
  `kind` enum('start','join','leave','retreat','death','end') NOT NULL,
  `hp_pct` tinyint unsigned NOT NULL DEFAULT 0,
  `power_type` tinyint NOT NULL DEFAULT -1,
  `power_pct` tinyint unsigned NOT NULL DEFAULT 0,
  `pressure_now` float NOT NULL DEFAULT 0,
  `line_now` float DEFAULT NULL,
  `ready` varchar(255) NOT NULL DEFAULT '',
  `on_cd` varchar(255) NOT NULL DEFAULT '',
  `c_entry` int unsigned DEFAULT NULL,
  `c_level` tinyint unsigned DEFAULT NULL,
  `c_rank` enum('normal','elite','rare') DEFAULT NULL,
  `c_hp_pct` tinyint unsigned DEFAULT NULL,
  `c_max_hp` bigint unsigned DEFAULT NULL,
  `c_left` enum('killed','fled','evaded','alive') DEFAULT NULL,
  PRIMARY KEY (`fight_id`,`seq`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
