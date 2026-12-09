-- The never-spawned credit creature of the research-notes objective: a KillCredit entry needs a template,
-- or the loader clears the link.
DELETE FROM `creature_template` WHERE `entry` = 218687;
INSERT INTO `creature_template` (`entry`,`name`,`faction`,`npcflag`,`unit_class`,`unit_flags`,`unit_flags2`,`type`,`flags_extra`,`VerifiedBuild`) VALUES
(218687,'Research notes collected',35,0,1,0,2048,7,128,0);

-- A hostile, level-scaled fungarian on the top floor of the research building, whose kill credits the
-- research-notes objective.
UPDATE `creature_template` SET `faction` = 14, `KillCredit1` = 218687 WHERE `entry` = 219019;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2797 WHERE `Entry` = 219019 AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` BETWEEN 99816541 AND 99816542;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99816541,219019,2552,0,0,'0',0,0,0,754.841,-1386.65,79.78,3.278,60,0,0),
(99816542,219019,2552,0,0,'0',0,0,0,751.5,-1393.0,79.78,1.9,60,0,0);
