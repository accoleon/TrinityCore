CREATE TABLE IF NOT EXISTS `battlenet_account_achievement_progress` (
  `battlenetAccountId` int unsigned NOT NULL,
  `criteria` int unsigned NOT NULL,
  `counter` bigint unsigned NOT NULL DEFAULT '0',
  `date` bigint NOT NULL DEFAULT '0',
  PRIMARY KEY (`battlenetAccountId`,`criteria`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
