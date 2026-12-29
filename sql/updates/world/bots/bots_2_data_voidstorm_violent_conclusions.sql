-- Violent Conclusions (88708): Matrean the Void-Consumed in the Underground Burrows.
-- Point: Zygor. Ground z: the navmesh floor. Level scaling: the zone's (3321). Estimates: the respawn, the wander distance.

DELETE FROM `creature` WHERE `guid` BETWEEN 99988151 AND 99988151;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988151, 239598, 2771, 1022.6, 798.1, -396.69, 0.8, 90, 5, 1);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry`=239598;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3321, `HealthScalingExpansion`=11 WHERE `Entry`=239598 AND `DifficultyID`=0;
