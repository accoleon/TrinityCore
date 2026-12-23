-- Hunter pet stats (pet_levelstats creature_entry 1, the row every hunter pet uses) for levels 81-90.
-- The TDB rows for these levels are all 1 (hp, mana, armor and every stat), so a level 81-90 pet gets
-- near-zero health. The rows below extrapolate levels 70-80 linearly (per level: hp +111, armor +299,
-- str +3, agi +3, sta +5, inte +1, spi +2) from the level 80 row.

DELETE FROM `pet_levelstats` WHERE `creature_entry`=1 AND `level` IN (86, 87, 88, 89, 90);
INSERT INTO `pet_levelstats` (`creature_entry`, `level`, `hp`, `mana`, `armor`, `str`, `agi`, `sta`, `inte`, `spi`) VALUES
(1, 86, 5827, 1, 11578, 210, 176, 386, 76, 127),
(1, 87, 5938, 1, 11877, 213, 179, 391, 77, 129),
(1, 88, 6049, 1, 12176, 216, 182, 396, 78, 131),
(1, 89, 6160, 1, 12475, 219, 185, 401, 79, 133),
(1, 90, 6271, 1, 12774, 222, 188, 406, 80, 135);
UPDATE `pet_levelstats` SET `hp`=5272, `armor`=10083, `str`=195, `agi`=161, `sta`=361, `inte`=71, `spi`=117 WHERE `creature_entry`=1 AND `level`=81;
UPDATE `pet_levelstats` SET `hp`=5383, `armor`=10382, `str`=198, `agi`=164, `sta`=366, `inte`=72, `spi`=119 WHERE `creature_entry`=1 AND `level`=82;
UPDATE `pet_levelstats` SET `hp`=5494, `armor`=10681, `str`=201, `agi`=167, `sta`=371, `inte`=73, `spi`=121 WHERE `creature_entry`=1 AND `level`=83;
UPDATE `pet_levelstats` SET `hp`=5605, `armor`=10980, `str`=204, `agi`=170, `sta`=376, `inte`=74, `spi`=123 WHERE `creature_entry`=1 AND `level`=84;
UPDATE `pet_levelstats` SET `hp`=5716, `armor`=11279, `str`=207, `agi`=173, `sta`=381, `inte`=75, `spi`=125 WHERE `creature_entry`=1 AND `level`=85;
