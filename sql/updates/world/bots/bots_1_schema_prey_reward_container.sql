CREATE TABLE IF NOT EXISTS `prey_reward_container` (
  `ItemID` int unsigned NOT NULL,
  `BonusListID` int NOT NULL COMMENT 'rank 1 of the upgrade track of the piece of equipment, 0 for none',
  `ItemLevel` int unsigned NOT NULL COMMENT 'the item level that rank gives',
  `WeeklyItemID` int unsigned NOT NULL COMMENT 'can be in the first four containers of the week',
  `WeeklyItemChance` float NOT NULL,
  `Comment` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`ItemID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
