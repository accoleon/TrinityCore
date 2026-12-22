-- Den of Nalorakk, Sentinel of Winter 244100.
-- bot_boss_arena: the floor inside the blizzard's edge, where Blizzard's Wrath 1236289 does not run: the largest disc inside
-- the edge boss_sentinel_of_winter.cpp BlizzardEdge names (29 yd at 4582,-5210), less 1 yd.
DELETE FROM `bot_boss_arena` WHERE `entry` = 244100;
INSERT INTO `bot_boss_arena` (`entry`,`radius`,`centre_x`,`centre_y`,`centre_z`,`comment`) VALUES
(244100,28,4582,-5210,52.18,'Sentinel of Winter arena: the disc inside the blizzard edge (Blizzard''s Wrath 1236289 past it)');
