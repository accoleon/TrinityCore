-- The startup stage file (Bot.Stage.File) runs once per characters database: the file's name and content hash are recorded when its run is done.
CREATE TABLE IF NOT EXISTS `bot_stage_startup` (
  `file` VARCHAR(255) NOT NULL,
  `content_hash` CHAR(40) NOT NULL,
  `done_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`file`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
