-- The kill objective's creature is hostile and level-scaled, with a spawn at the guide point.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 226300;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2677 WHERE `Entry` = 226300 AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` = 99819800;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99819800,226300,2552,0,0,'0',0,0,0,2102.99,-3483.29,154.71,0.801088,300,0,0);
