-- Hostile, level-scaled creatures of the mine's quest objectives, with their spawns; the talk-to creature
-- stays friendly and needs no npcflag (the bot's talk credit is TalkedToCreature).
UPDATE `creature_template` SET `faction` = 14, `unit_flags2` = 2048, `BaseAttackTime` = 2000 WHERE `entry` IN (217624,217963,218423);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2797 WHERE `Entry` IN (217624,217963,218423) AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` BETWEEN 99816601 AND 99816612;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99816601,217624,2552,0,0,'0',0,0,0,959.4,-1294.36,56.7,3.2,60,0,0),
(99816602,217624,2552,0,0,'0',0,0,0,925.21,-1311.45,57.9,3.2,60,0,0),
(99816603,217624,2552,0,0,'0',0,0,0,918.94,-1305.47,57.08,3.2,60,0,0),
(99816604,219218,2552,0,0,'0',0,0,0,913.81,-1294.36,56.9,3.2,300,0,0),
(99816605,217963,2552,0,0,'0',0,0,0,959.4,-1294.36,56.7,3.2,60,0,0),
(99816606,217963,2552,0,0,'0',0,0,0,925.21,-1311.45,57.9,3.2,60,0,0),
(99816607,217963,2552,0,0,'0',0,0,0,856.83,-1345.63,39.1,3.2,60,0,0),
(99816608,217963,2552,0,0,'0',0,0,0,840.88,-1321.7,39.2,3.2,60,0,0),
(99816609,218423,2552,0,0,'0',0,0,0,959.4,-1294.36,56.7,3.2,60,0,0),
(99816610,218423,2552,0,0,'0',0,0,0,902.42,-1294.36,56.9,3.2,60,0,0),
(99816611,218423,2552,0,0,'0',0,0,0,856.83,-1345.63,39.1,3.2,60,0,0),
(99816612,218423,2552,0,0,'0',0,0,0,840.88,-1321.7,39.2,3.2,60,0,0);
