CREATE TABLE IF NOT EXISTS `club_message` (
  `clubId` bigint unsigned NOT NULL,
  `streamId` bigint unsigned NOT NULL,
  `epoch` bigint unsigned NOT NULL COMMENT 'MessageId.epoch - microseconds since unix epoch',
  `position` bigint unsigned NOT NULL COMMENT 'MessageId.position - monotonic per (club, stream)',
  `authorAccountId` int unsigned NOT NULL DEFAULT '0',
  `authorGuid` bigint unsigned NOT NULL,
  `content` text COLLATE utf8mb4_unicode_ci NOT NULL,
  `createdTime` bigint unsigned NOT NULL DEFAULT '0' COMMENT 'unix seconds, for age based retention',
  PRIMARY KEY (`clubId`,`streamId`,`epoch`,`position`),
  KEY `idx_createdTime` (`createdTime`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
