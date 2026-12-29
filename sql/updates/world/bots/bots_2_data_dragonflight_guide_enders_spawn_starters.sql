-- Spawns for the Dragonflight guide quest enders that have none, and the creature_queststarter rows for the quests whose
-- Zygor accept step talks to them. Positions: Shiri 185472, Scalecommanders 199199 / 199204 and Tukkaraq 200558 are
-- LoreWalker world.creature rows (phase 0). Scalecommander Emberthal 199135 / 199141, Celormu 199118, Madam Shadow 203968
-- and the Demonic Gateway 405307 stand at the Zygor turn-in point with z from the navmesh; Madam Shadow is moved about
-- 3 yd off Korgol Crushskull (55402) onto the same wooden floor (z 17.07, as the bot-position floor read). Heleth the Wise 197100 and Venderthvan 197201 stand on the upper
-- layer (z ~1331) of the Zygor points 45.90,25.98 / 45.94,25.97 / 45.83,25.99, whose exact points are off the mesh.

DELETE FROM `creature` WHERE `guid` IN (99483100, 99483101, 99483102, 99483103, 99483104, 99483105, 99483106, 99483107);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99483100, 185472, 1, 1603.94, -4357.01, 21.33, 2.225, 300),
(99483101, 199199, 2444, 6398.37, -2540.41, 12.83, 2.045, 300),
(99483102, 199204, 2444, 6422.75, -2550.73, 12.31, 0.873, 300),
(99483103, 200558, 2444, 6426.2, -2497.87, 13.8, 3.829, 300),
(99483104, 199135, 2444, 6125.2, -3598.1, 197.34, 0, 300),
(99483105, 199141, 2444, 6067.5, -3603.1, 199.63, 0, 300),
(99483106, 203968, 974, -4303.5, 6390.5, 17.07, 5.58, 300),
(99483107, 199118, 2444, -410, 148.3, 543.9, 0, 300);

DELETE FROM `creature_queststarter` WHERE `id` IN (197100, 197201, 199135, 199141, 203968);
DELETE FROM `creature_queststarter` WHERE `id`=193411 AND `quest` IN (72483, 72484);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(193411, 72483),
(193411, 72484),
(197100, 71094),
(197100, 71095),
(197201, 71096),
(197201, 71097),
(199135, 72514),
(199141, 72515),
(203968, 75539),
(203968, 75540);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry`=193411;
UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (197100, 199135, 199141, 203968);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=197201;

DELETE FROM `gameobject` WHERE `guid`=99505100;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99505100, 405307, 974, -4094.2, 6157.8, 15.71, 1, 300, 255, 1);
