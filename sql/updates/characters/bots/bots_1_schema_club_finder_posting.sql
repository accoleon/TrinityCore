CREATE TABLE IF NOT EXISTS `club_finder_posting` (
  `postingId` int unsigned NOT NULL,
  `clubId` bigint unsigned NOT NULL DEFAULT '0',
  `name` varchar(96) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  `description` text COLLATE utf8mb4_unicode_ci,
  `recruitingSpecs` bigint unsigned NOT NULL DEFAULT '0',
  `recruitmentFlags` int unsigned NOT NULL DEFAULT '0',
  `itemLevelRequirement` int unsigned NOT NULL DEFAULT '0',
  `avatarId` int unsigned NOT NULL DEFAULT '0',
  `displayFlags` int unsigned NOT NULL DEFAULT '0',
  `type` tinyint unsigned NOT NULL DEFAULT '1',
  `crossFaction` tinyint unsigned NOT NULL DEFAULT '0',
  `lastPosterGuid` bigint unsigned NOT NULL DEFAULT '0',
  `lastUpdatedTime` bigint NOT NULL DEFAULT '0',
  PRIMARY KEY (`postingId`),
  UNIQUE KEY `idx_clubId` (`clubId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
