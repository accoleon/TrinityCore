CREATE TABLE IF NOT EXISTS `prey_reward_bonus_roll` (
  `Difficulty` tinyint unsigned NOT NULL,
  `BonusRollID` int unsigned NOT NULL COMMENT 'BonusRoll.db2',
  `CurrencyID` int unsigned NOT NULL,
  `Cost` int unsigned NOT NULL,
  `BonusListID` int NOT NULL COMMENT 'rank 1 of the upgrade track of the piece of equipment',
  `ItemLevel` int unsigned NOT NULL COMMENT 'the item level that rank gives',
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`Difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
