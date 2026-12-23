-- Warmonger Kharad (190932), the kill objective of quest 70244 "Nokhud Can Come of This": a hostile Nokhud
-- (faction 14) with one spawn in Ohn'ahran Plains, position and respawn from the reference world DB.

DELETE FROM `creature` WHERE `guid`=99467475;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`) VALUES
(99467475, 190932, 2444, -642.003, 1053.44, 409.865, 1.72278, 0, 0, 0, 0);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=190932;
