-- Mistcrest awards of the season's content, and the removal of the Mistcrest cap
-- Heroic (2) and Mythic (23) season pool dungeon
-- Mythic+ by keystone level
-- season raid boss: Raid Finder (17), Normal (14), Heroic (15), Mythic (16)
-- delve tiers 4-11
-- no Mistcrest cap

DELETE FROM `season_crest_reward` WHERE `Source` IN (1, 2, 3, 4);
INSERT INTO `season_crest_reward` (`Source`, `RangeMin`, `RangeMax`, `CurrencyID`, `Amount`) VALUES
(1, 2, 2, 3443, 10),
(1, 23, 23, 3444, 10),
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
(3, 14, 14, 3444, 15),
(3, 15, 15, 3445, 15),
(3, 16, 16, 3446, 15),
(3, 17, 17, 3443, 15),
(4, 4, 4, 3442, 10),
(4, 5, 6, 3443, 10),
(4, 7, 10, 3444, 10),
(4, 11, 11, 3445, 10);

UPDATE `world_state` SET `DefaultValue`=0 WHERE `ID` IN (30933, 30934);
