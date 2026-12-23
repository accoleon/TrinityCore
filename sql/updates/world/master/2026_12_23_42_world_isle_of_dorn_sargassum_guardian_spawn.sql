-- A hostile, level-scaled creature with one spawn for the quest that needs its kill.
UPDATE `creature_template` SET `faction` = 14, `unit_flags2` = 2048, `BaseAttackTime` = 2000 WHERE `entry` = 212582;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2797 WHERE `Entry` = 212582 AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` = 99859548;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99859548,212582,2552,0,0,'0',0,0,0,1039.08,-3687.34,1.09,3.94,300,0,0);
