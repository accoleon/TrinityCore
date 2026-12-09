-- The kill objective's creature is hostile and level-scaled, with a spawn at the guide point.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 226294;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2677 WHERE `Entry` = 226294 AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` = 99816630;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99816630,226294,2552,0,0,'0',0,0,0,1985.99,-2223.08,13.1638,0.168268,300,0,0);
