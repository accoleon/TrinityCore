-- Objects and creatures the Midnight story campaigns' quests need and the world had not.

-- Amani Clarion Call (86711): the three war drums.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99475500 AND 99475502;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475500, 568036, 0, '0', 5048.41, -6111.83, 182.37, 0, 0, 1, 10, 255, 1),
(99475501, 568842, 0, '0', 5039.41, -6238.96, 170.62, 0, 0, 1, 10, 255, 1),
(99475502, 568843, 0, '0', 5031.73, -6408.47, 180.60, 0, 0, 1, 10, 255, 1);

-- Dancing with Death (86562) is offered by Lothraxion where the quest before it ends.
DELETE FROM `creature_queststarter` WHERE `id` = 235530 AND `quest` = 86562;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (235530, 86562);

-- Sunwell Channelers around the Sunwell, each renewed by Faol's Blessing (86838).
DELETE FROM `creature` WHERE `guid` BETWEEN 99402000 AND 99402009;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99402000, 237563, 0, '0', 10989.6, -4627.41, 34.12, 0.37, 60),
(99402001, 237563, 0, '0', 11000.1, -4643.73, 34.12, 0.99, 60),
(99402002, 237563, 0, '0', 11016.3, -4645.65, 34.12, 1.51, 60),
(99402003, 237563, 0, '0', 11030.8, -4642.13, 34.12, 2.03, 60),
(99402004, 237563, 0, '0', 11045.9, -4626.13, 34.12, 2.81, 60),
(99402005, 237563, 0, '0', 11044, -4605.33, 34.12, 3.55, 60),
(99402006, 237563, 0, '0', 11034, -4592.53, 34.12, 4.12, 60),
(99402007, 237563, 0, '0', 11018.6, -4587.73, 34.12, 4.69, 60),
(99402008, 237563, 0, '0', 11003, -4587.09, 34.12, 5.18, 60),
(99402009, 237563, 0, '0', 10993.4, -4599.25, 34.12, 5.67, 60);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 237563 AND `ScriptName` = '';
DELETE FROM `smart_scripts` WHERE `entryorguid` = 237563 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(237563, 0, 0, 0, 8, 0, 100, 0, 1224826, 85, 1246101, 2, 7, 'Sunwell Channeler - On hit by Faol''s Blessing - Invoker casts Kill Credit');

-- Iceberry Bushes of Harandar (86911): the bushes and what they hold.
UPDATE `gameobject_template` SET `Data1` = 527117 WHERE `entry` = 527117;
DELETE FROM `gameobject_loot_template` WHERE `Entry` = 527117;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(527117, 0, 239014, 100, 1, 1, 0, 1, 1, NULL);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99475510 AND 99475519;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475510, 527117, 2694, '0', 207, 822, 1151.19, 0, 0, 1, 60, 255, 1),
(99475511, 527117, 2694, '0', 215, 826, 1151.12, 0, 0, 1, 60, 255, 1),
(99475512, 527117, 2694, '0', 198, 828, 1149.93, 0, 0, 1, 60, 255, 1),
(99475513, 527117, 2694, '0', 212, 812, 1151.69, 0, 0, 1, 60, 255, 1),
(99475514, 527117, 2694, '0', 201, 813, 1150.66, 0, 0, 1, 60, 255, 1),
(99475515, 527117, 2694, '0', 221, 817, 1150.65, 0, 0, 1, 60, 255, 1),
(99475516, 527117, 2694, '0', 192, 820, 1149.9, 0, 0, 1, 60, 255, 1),
(99475517, 527117, 2694, '0', 210, 836, 1149.7, 0, 0, 1, 60, 255, 1),
(99475518, 527117, 2694, '0', 219, 834, 1150.19, 0, 0, 1, 60, 255, 1),
(99475519, 527117, 2694, '0', 197, 837, 1149.04, 0, 0, 1, 60, 255, 1);
