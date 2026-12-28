-- Root Cause (38655) and the Tears of Elune (38662), both at the corrupted temple. The Twisted Roots (chests 243952,
-- 243953, 243954) stand around it and hold the quest's samples; the number of roots, their places and the samples per root are
-- a reconstruction. 93254 is the invisible trigger of the Tears of Elune's arrival credit.

UPDATE `creature_template` SET `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry` IN (93254);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (93254);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(93254, 0, 0, 0, 10, 1, 20, 0, 0, 1, 33, 93254, 0, 7, 0, 0, 'Player in line of sight (20 yd) - Quest credit: Tears of Elune found');

DELETE FROM `gameobject` WHERE `guid` IN (99572020, 99572021, 99572022, 99572023, 99572024, 99572025, 99572026, 99572027, 99572028, 99572029, 99572030, 99572031, 99572032, 99572033);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99572020, 243952, 1220, '0', 2978, 6360, 243.6, 0.0, 0.0, 1.0, 60, 255, 1),
(99572021, 243953, 1220, '0', 2950, 6373, 234.5, 1.3, 0.605186, 0.796084, 60, 255, 1),
(99572022, 243954, 1220, '0', 2960, 6400, 225, 2.6, 0.963558, 0.267499, 60, 255, 1),
(99572023, 243952, 1220, '0', 2940, 6400, 223.5, 3.9, 0.92896, -0.370181, 60, 255, 1),
(99572024, 243953, 1220, '0', 2915, 6370, 224, 5.2, 0.515501, -0.856889, 60, 255, 1),
(99572025, 243954, 1220, '0', 2890, 6300, 210, 0.22, 0.109778, 0.993956, 60, 255, 1),
(99572026, 243952, 1220, '0', 2889, 6336, 211.8, 1.52, 0.688921, 0.724836, 60, 255, 1),
(99572027, 243953, 1220, '0', 2855, 6415, 215.5, 2.82, 0.9871, 0.160104, 60, 255, 1),
(99572028, 243954, 1220, '0', 2846, 6380, 218.1, 4.12, 0.882707, -0.469923, 60, 255, 1),
(99572029, 243952, 1220, '0', 2880, 6445, 211.5, 5.42, 0.418318, -0.908301, 60, 255, 1),
(99572030, 243953, 1220, '0', 2920, 6480, 206.5, 0.44, 0.21823, 0.975897, 60, 255, 1),
(99572031, 243954, 1220, '0', 2977, 6543, 207.4, 1.74, 0.764329, 0.644827, 60, 255, 1),
(99572032, 243952, 1220, '0', 3000, 6470, 207.4, 3.04, 0.99871, 0.050774, 60, 255, 1),
(99572033, 243953, 1220, '0', 2985, 6440, 206.5, 4.34, 0.825785, -0.563985, 60, 255, 1);

UPDATE `gameobject_template` SET `Data1`=`entry` WHERE `entry` IN (243952, 243953, 243954);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (243952, 243953, 243954);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `MinCount`, `MaxCount`, `Comment`) VALUES
(243952, 0, 128680, 100, 1, 3, 5, 'Twisted Root - Corrupted Root Sample'),
(243953, 0, 128680, 100, 1, 3, 5, 'Twisted Root - Corrupted Root Sample'),
(243954, 0, 128680, 100, 1, 3, 5, 'Twisted Root - Corrupted Root Sample');
