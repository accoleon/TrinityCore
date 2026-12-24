-- Creatures that are the only source of a quest objective wander the documented grounds, attackable at the zone's level range, and the quest's ender stands beside its neighbour
-- A quest chest with personal loot stands at its documented point and fills from the loot list of its personal loot id

DELETE FROM `creature` WHERE `guid` IN (99858001, 99858002, 99858003, 99858004, 99858005, 99858006, 99858007, 99858008, 99858009, 99858010, 99858011, 99858012, 99858013, 99858014, 99858015, 99858016, 99858017, 99858018);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99858001, 242604, 7653.76, -3640.91, 30.17, 5.23, 120, 8, 1),
(99858002, 242604, 7703.98, -3659.74, 31.61, 5.23, 120, 8, 1),
(99858003, 242604, 7703.98, -3678.57, 24.34, 5.23, 120, 8, 1),
(99858004, 242604, 7678.87, -3678.57, 22.97, 5.23, 120, 8, 1),
(99858005, 242604, 7816.96, -3716.23, 23.27, 5.23, 120, 8, 1),
(99858006, 242604, 7738.28, -3775.7, 25.01, 3.88, 120, 8, 1),
(99858007, 242520, 7744.7, -3655.89, 27.22, 4.16, 120, 8, 1),
(99858008, 242520, 7754.19, -3659.74, 27.6, 5.23, 120, 8, 1),
(99858009, 242520, 7666.31, -3697.4, 26.33, 5.23, 120, 8, 1),
(99858010, 242520, 7757.38, -3765.83, 22.96, 4.11, 120, 8, 1),
(99858011, 242520, 7729.08, -3753.89, 22.85, 5.23, 120, 8, 1),
(99858012, 242521, 7729.08, -3640.91, 29.16, 5.23, 120, 8, 1),
(99858013, 242521, 7766.75, -3659.74, 31.41, 5.23, 120, 8, 1),
(99858014, 242521, 7653.76, -3697.4, 28.94, 5.23, 120, 8, 1),
(99858015, 242521, 7795.13, -3721.27, 23.49, 0.68, 120, 8, 1),
(99858016, 242521, 7709.4, -3735.19, 24.21, 2.82, 120, 8, 1),
(99858017, 240416, 7717.97, -3448.16, 48.45, 3.78, 60, 5, 1),
(99858018, 240421, 7708.37, -3586.31, 37.2, 2.25, 300, 0, 0);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=240416;
UPDATE `creature_template` SET `faction`=7 WHERE `entry` IN (242520, 242521, 242604);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (240416, 242520, 242521, 242604);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(242520, 0, 3321, 11, 0.4, 321847, 1, 242520),
(242521, 0, 3321, 11, 1, 321848, 1, 242521),
(242604, 0, 3321, 11, 0.5, 322010, 1, 242604);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`, `SkinLootID`) VALUES
(240416, 0, 3321, 11, 3, 319614, 2147483720, 240416, 240416);

DELETE FROM `gameobject` WHERE `guid`=99858001;
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99858001, 526810, 7703.98, -3443.21, 47.41, 4.12203, -0.88223, 0.470819, 60, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=132801;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(132801, 0, 241192, 1);
