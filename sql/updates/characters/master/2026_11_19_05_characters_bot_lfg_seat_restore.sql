-- Item 1099: a bot logged out by a worldserver shutdown while its finder state is
-- `dungeon` / `finished-dungeon` keeps its seat spec and era; what it is to go back to
-- when it leaves the finder (and the seat it held) is kept here, one row per bot.
-- `BotLfgMgr::StopBot` writes the row, the bot's next login reads it back as its
-- pending restore, `BotLfgMgr::RestoreAfterLfg` deletes it once the restore ran.
CREATE TABLE IF NOT EXISTS `bot_lfg_seat_restore` (
  `guid` BIGINT UNSIGNED NOT NULL COMMENT 'characters.guid of the bot',
  `role` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'the finder seat (lfg::LfgRoles bit) the bot held',
  `dungeon_id` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'LFGDungeons id of the seat',
  `self_queue` TINYINT UNSIGNED NOT NULL DEFAULT 0 COMMENT '1 = QueueWithoutPlayer party, 0 = a wait fill',
  `restore_spec_id` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'ChrSpecialization id before the seat respec (0 = none)',
  `restore_era_record_id` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT 'UiChromieTimeExpansionInfo id before the seat (0 = none)',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='Bot finder seats kept over a worldserver shutdown (item 1099)';
