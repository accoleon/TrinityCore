CREATE TABLE IF NOT EXISTS `club_mention_view_marker` (
  `memberGuid` bigint unsigned NOT NULL,
  `lastViewTime` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'microseconds since unix epoch',
  PRIMARY KEY (`memberGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
