CREATE TABLE IF NOT EXISTS `bot_lfg_seat_restore` (
  `guid` bigint unsigned NOT NULL COMMENT 'characters.guid of the bot',
  `role` tinyint unsigned NOT NULL DEFAULT '0' COMMENT 'the finder seat (lfg::LfgRoles bit) the bot held',
  `dungeon_id` int unsigned NOT NULL DEFAULT '0' COMMENT 'LFGDungeons id of the seat',
  `self_queue` tinyint unsigned NOT NULL DEFAULT '0' COMMENT '1 = QueueWithoutPlayer party, 0 = a wait fill',
  `restore_spec_id` int unsigned NOT NULL DEFAULT '0' COMMENT 'ChrSpecialization id before the seat respec (0 = none)',
  `restore_era_record_id` int unsigned NOT NULL DEFAULT '0' COMMENT 'UiChromieTimeExpansionInfo id before the seat (0 = none)',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='Bot finder seats kept over a worldserver shutdown (item 1099)';
