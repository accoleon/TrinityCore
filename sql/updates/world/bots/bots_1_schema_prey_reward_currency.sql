CREATE TABLE IF NOT EXISTS `prey_reward_currency` (
  `Difficulty` tinyint unsigned NOT NULL,
  `CurrencyID` int unsigned NOT NULL,
  `Amount` int unsigned NOT NULL,
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`,`CurrencyID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
