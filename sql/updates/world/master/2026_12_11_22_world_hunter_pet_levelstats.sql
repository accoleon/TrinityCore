-- Hunter pet stats (pet_levelstats creature_entry 1, the row every hunter pet uses) for levels 81-90.
-- The TDB rows for these levels are all 1 (hp, mana, armor and every stat), so a level 81-90 pet gets
-- near-zero health. The rows below extrapolate levels 70-80 linearly (per level: hp +111, armor +299,
-- str +3, agi +3, sta +5, inte +1, spi +2) from the level 80 row.
DELETE FROM `pet_levelstats` WHERE `creature_entry` = 1 AND `level` BETWEEN 81 AND 90;
INSERT INTO `pet_levelstats` (`creature_entry`,`level`,`hp`,`mana`,`armor`,`str`,`agi`,`sta`,`inte`,`spi`) VALUES
(1,81,5272,1,10083,195,161,361,71,117),
(1,82,5383,1,10382,198,164,366,72,119),
(1,83,5494,1,10681,201,167,371,73,121),
(1,84,5605,1,10980,204,170,376,74,123),
(1,85,5716,1,11279,207,173,381,75,125),
(1,86,5827,1,11578,210,176,386,76,127),
(1,87,5938,1,11877,213,179,391,77,129),
(1,88,6049,1,12176,216,182,396,78,131),
(1,89,6160,1,12475,219,185,401,79,133),
(1,90,6271,1,12774,222,188,406,80,135);
