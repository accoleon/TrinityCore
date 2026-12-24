CREATE TABLE IF NOT EXISTS `club_finder_application` (
  `postingId` int unsigned NOT NULL,
  `playerGuid` bigint unsigned NOT NULL,
  `comment` text COLLATE utf8mb4_unicode_ci,
  `specs` bigint unsigned NOT NULL DEFAULT '0',
  `status` tinyint unsigned NOT NULL DEFAULT '1' COMMENT 'PlayerClubRequestStatus: 1=Pending, 2=AutoApproved, 3=Declined, 4=Approved, 5=Joined, 6=JoinedAnother, 7=Canceled',
  `lastUpdatedTime` bigint NOT NULL DEFAULT '0',
  PRIMARY KEY (`postingId`,`playerGuid`),
  KEY `idx_playerGuid` (`playerGuid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
