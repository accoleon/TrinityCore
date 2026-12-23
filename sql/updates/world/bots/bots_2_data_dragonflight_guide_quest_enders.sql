-- Quest enders for Dragonflight guide turn-ins with no ender row: each ender is the NPC the Zygor guide's turn-in step talks to;
-- Fel Suspicions 75639 ends at the Demonic Gateway questgiver gameobject 405307.
-- A quest ender carries the questgiver npcflag; without it the core refuses the turn-in.

DELETE FROM `creature_questender` WHERE `id` IN (185472, 188297, 192091, 192438, 192543, 193411, 193450, 196066, 197100, 197201, 198846, 199118, 199119, 199120, 199135, 199141, 199199, 199204, 200558, 200727, 201291, 202788, 203968);
DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((185599, 72268), (185878, 72267), (186188, 72656), (186240, 73026), (187678, 72269), (189198, 69904), (189569, 66458), (190000, 72939), (190000, 73091), (190000, 73227), (190239, 66586), (193362, 72266), (195899, 69992), (195912, 70055), (199201, 73694));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(185472, 66959),
(185599, 72268),
(185878, 72267),
(186188, 72656),
(186240, 73026),
(187678, 72269),
(188297, 66998),
(189198, 69904),
(189569, 66458),
(190000, 72939),
(190000, 73091),
(190000, 73227),
(190239, 66586),
(192091, 70747),
(192438, 69965),
(192543, 67154),
(193362, 72266),
(193411, 72481),
(193411, 72482),
(193450, 69923),
(193450, 70048),
(195899, 69992),
(195912, 70055),
(196066, 72773),
(197100, 71094),
(197201, 71095),
(197201, 71096),
(197201, 71097),
(198846, 72708),
(198846, 72709),
(199118, 72483),
(199118, 72484),
(199119, 72485),
(199119, 72486),
(199120, 72487),
(199120, 72488),
(199135, 72513),
(199141, 72514),
(199141, 72515),
(199199, 73142),
(199199, 73179),
(199199, 73190),
(199199, 73194),
(199199, 74883),
(199201, 73694),
(199204, 73114),
(199204, 73140),
(199204, 73178),
(199204, 73398),
(200558, 73141),
(200558, 73715),
(200558, 75026),
(200727, 73189),
(200727, 75024),
(201291, 73191),
(201291, 75025),
(202788, 75985),
(203968, 75538),
(203968, 75539),
(203968, 75540),
(203968, 76155),
(203968, 76430);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (185599, 190239, 192091, 192543, 195912, 199118, 199119, 199120, 199199, 199201, 199204, 200558, 202788);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry`=185878;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (186188, 189198, 190000, 196066);
UPDATE `creature_template` SET `KillCredit1`=203932, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=186240;
UPDATE `creature_template` SET `KillCredit1`=187658, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=187678;
UPDATE `creature_template` SET `faction`=3278, `npcflag`=2 WHERE `entry`=188297;
UPDATE `creature_template` SET `faction`=3270, `npcflag`=2 WHERE `entry` IN (192438, 201291);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=193450;
UPDATE `creature_template` SET `faction`=35, `npcflag`=130 WHERE `entry`=198846;
UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry`=200727;

DELETE FROM `gameobject_questender` WHERE `id`=405307;
INSERT INTO `gameobject_questender` (`id`, `quest`) VALUES
(405307, 75639);
