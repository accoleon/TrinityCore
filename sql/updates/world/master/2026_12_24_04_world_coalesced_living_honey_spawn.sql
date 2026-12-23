-- Hostile, level-scaled quest creature with a wandering spawn so its drop can be looted.
UPDATE `creature_template` SET `faction` = 14, `unit_flags2` = 2048, `BaseAttackTime` = 2000 WHERE `entry` = 217833;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2677, `HealthModifier` = 0.375, `DamageModifier` = 0.1 WHERE `Entry` = 217833 AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` = 99895001;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99895001,217833,2552,0,0,'0',0,0,0,2682.61,-4356.92,15.6996,4.34238,120,10,1);
