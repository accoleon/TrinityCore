CREATE TABLE IF NOT EXISTS `account_warband_groups` (
  `id` bigint unsigned NOT NULL,
  `accountId` int unsigned NOT NULL,
  `realmId` int unsigned NOT NULL DEFAULT '1',
  `orderIndex` tinyint unsigned NOT NULL,
  `name` varchar(257) COLLATE utf8mb4_unicode_ci NOT NULL,
  `warbandSceneId` int unsigned NOT NULL DEFAULT '0',
  `flags` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`accountId`,`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
CREATE TABLE IF NOT EXISTS `account_warband_group_members` (
  `accountId` int unsigned NOT NULL,
  `realmId` int unsigned NOT NULL DEFAULT '1',
  `groupId` bigint unsigned NOT NULL,
  `characterGuid` bigint unsigned NOT NULL,
  `placementId` int unsigned NOT NULL,
  `type` int unsigned NOT NULL DEFAULT '0',
  PRIMARY KEY (`accountId`,`groupId`,`characterGuid`),
  CONSTRAINT `fk_warband_group` FOREIGN KEY (`accountId`, `groupId`) REFERENCES `account_warband_groups` (`accountId`, `id`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
