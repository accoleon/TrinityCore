CREATE TABLE IF NOT EXISTS `bot_stage_startup` (
  `file` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL,
  `content_hash` char(40) COLLATE utf8mb4_unicode_ci NOT NULL,
  `done_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`file`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
