-- Warband (Battle.net account) achievements: account-flagged achievements (ACHIEVEMENT_FLAG_ACCOUNT)
-- and the progress of their account criteria, shared by every character of the Battle.net account.
CREATE TABLE IF NOT EXISTS `battlenet_account_achievement` (
  `battlenetAccountId` int unsigned NOT NULL,
  `achievement` int unsigned NOT NULL,
  `date` bigint NOT NULL DEFAULT '0',
  PRIMARY KEY (`battlenetAccountId`,`achievement`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `battlenet_account_achievement_progress` (
  `battlenetAccountId` int unsigned NOT NULL,
  `criteria` int unsigned NOT NULL,
  `counter` bigint unsigned NOT NULL DEFAULT '0',
  `date` bigint NOT NULL DEFAULT '0',
  PRIMARY KEY (`battlenetAccountId`,`criteria`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
