-- A quest kill target that also drops a quest item: hostile to both factions, scaled by the quest's content
-- tuning, and spawned beside the quest's point of interest on the walkable floor.
UPDATE `creature_template` SET `faction` = 14, `BaseAttackTime` = 2000 WHERE `entry` = 237394;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3085 WHERE `Entry` = 237394 AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` = 99880010;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99880010,237394,0,0,0,'0',0,0,0,0,6616,-3987,91.7,2.36,60,0,0);
