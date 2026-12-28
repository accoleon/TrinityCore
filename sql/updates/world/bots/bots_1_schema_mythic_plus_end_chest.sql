CREATE TABLE IF NOT EXISTS `mythic_plus_end_chest` (
  `MapChallengeModeID` int unsigned NOT NULL COMMENT 'MapChallengeMode.ID',
  `GameObjectID` int unsigned NOT NULL COMMENT 'gameobject_template.entry: a chest with a Dungeon Encounter (Data25)',
  `PositionX` float DEFAULT NULL COMMENT 'NULL: beside the final boss',
  `PositionY` float DEFAULT NULL,
  `PositionZ` float DEFAULT NULL,
  `Orientation` float DEFAULT NULL,
  PRIMARY KEY (`MapChallengeModeID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
