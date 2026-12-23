-- A creature that is the only source of a quest item wanders the grounds at the documented points, neutral and attackable at the zone's level range
-- The quest giver stands on the building's floor, not on the terrain under it

DELETE FROM `creature` WHERE `guid` IN (99482760, 99856001, 99856002, 99856003, 99856004, 99856005, 99856006);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99482760, 250888, 7929.95, -4262.27, 33.15, 5.22713, 300, 0, 0),
(99856001, 247649, 8017.83, -4224.62, 29.33, 0.6, 120, 5, 1),
(99856002, 247649, 7955.06, -4224.62, 30.58, 1.6, 120, 5, 1),
(99856003, 247649, 7919.4, -4224.62, 31.86, 2.6, 120, 5, 1),
(99856004, 247649, 7955.06, -4243.44, 29.99, 3.6, 120, 5, 1),
(99856005, 247649, 8005.28, -4262.27, 28.27, 4.6, 120, 5, 1),
(99856006, 247649, 7934.95, -4259.27, 29.75, 5.6, 120, 5, 1);

UPDATE `creature_template` SET `faction`=7 WHERE `entry`=247649;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=247649;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(247649, 0, 3321, 11, 327162, 1, 247649);
