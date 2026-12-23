CREATE TABLE IF NOT EXISTS `prey_reward_journey` (
  `FromHunt` int unsigned NOT NULL,
  `CurrencyID` int unsigned NOT NULL,
  `Amount` int unsigned NOT NULL,
  PRIMARY KEY (`FromHunt`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
