CREATE TABLE IF NOT EXISTS `club_member_mention` (
  `clubId` bigint unsigned NOT NULL,
  `streamId` bigint unsigned NOT NULL,
  `memberGuid` bigint unsigned NOT NULL COMMENT 'the mentioned member',
  `epoch` bigint unsigned NOT NULL,
  `position` bigint unsigned NOT NULL,
  `authorGuid` bigint unsigned NOT NULL,
  `authorAccountId` int unsigned NOT NULL DEFAULT '0',
  `createdTime` bigint unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`memberGuid`,`epoch`,`position`),
  KEY `idx_createdTime` (`createdTime`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
