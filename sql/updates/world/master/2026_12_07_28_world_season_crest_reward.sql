-- Mistcrest awards of the season's content, and the removal of the Mistcrest cap
DROP TABLE IF EXISTS `season_crest_reward`;
CREATE TABLE `season_crest_reward` (
  `Source` tinyint unsigned NOT NULL COMMENT '1 season pool dungeon final encounter (value = Difficulty), 2 Mythic+ completion (value = keystone level), 3 season raid boss kill (value = Difficulty), 4 delve completion (value = tier)',
  `MinValue` int unsigned NOT NULL,
  `MaxValue` int unsigned NOT NULL,
  `CurrencyID` int unsigned NOT NULL COMMENT 'CurrencyTypes.ID',
  `Amount` int unsigned NOT NULL,
  PRIMARY KEY (`Source`, `MinValue`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO `season_crest_reward` (`Source`, `MinValue`, `MaxValue`, `CurrencyID`, `Amount`) VALUES
-- Heroic (2) and Mythic (23) season pool dungeon
(1, 2, 2, 3443, 10),
(1, 23, 23, 3444, 10),
-- Mythic+ by keystone level
(2, 2, 2, 3444, 12),
(2, 3, 3, 3444, 14),
(2, 4, 4, 3445, 10),
(2, 5, 5, 3445, 10),
(2, 6, 6, 3445, 12),
(2, 7, 7, 3445, 14),
(2, 8, 8, 3445, 18),
(2, 9, 9, 3446, 10),
(2, 10, 10, 3446, 10),
(2, 11, 11, 3446, 12),
(2, 12, 255, 3446, 14),
-- season raid boss: Raid Finder (17), Normal (14), Heroic (15), Mythic (16)
(3, 17, 17, 3443, 15),
(3, 14, 14, 3444, 15),
(3, 15, 15, 3445, 15),
(3, 16, 16, 3446, 15),
-- delve tiers 4-11
(4, 4, 4, 3442, 10),
(4, 5, 6, 3443, 10),
(4, 7, 10, 3444, 10),
(4, 11, 11, 3445, 10);

-- no Mistcrest cap
UPDATE `world_state` SET `DefaultValue` = 0 WHERE `ID` IN (30933, 30934);
