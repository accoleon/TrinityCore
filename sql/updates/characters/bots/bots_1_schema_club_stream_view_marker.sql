CREATE TABLE IF NOT EXISTS `club_stream_view_marker` (
  `clubId` bigint unsigned NOT NULL,
  `streamId` bigint unsigned NOT NULL,
  `memberGuid` bigint unsigned NOT NULL,
  `lastViewTime` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'microseconds since unix epoch',
  PRIMARY KEY (`clubId`,`streamId`,`memberGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
