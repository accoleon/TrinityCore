CREATE TABLE IF NOT EXISTS `mythic_plus_start_door` (
  `MapChallengeModeID` int unsigned NOT NULL COMMENT 'MapChallengeMode.ID',
  `GameObjectID` int unsigned NOT NULL COMMENT 'gameobject_template.entry: a door, closed during the countdown',
  `PositionX` float NOT NULL,
  `PositionY` float NOT NULL,
  `PositionZ` float NOT NULL,
  `Orientation` float NOT NULL,
  PRIMARY KEY (`MapChallengeModeID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
