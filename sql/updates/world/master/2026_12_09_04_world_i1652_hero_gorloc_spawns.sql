-- Hostile, level-scaled named gorlocs with spawns for the quest that needs their kills.
UPDATE `creature_template` SET `faction` = 14, `unit_flags2` = 2048, `BaseAttackTime` = 2000, `unit_class` = 1 WHERE `entry` IN (214544,214545,214546);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2677, `HealthModifier` = 0.45, `DamageModifier` = 0.1 WHERE `Entry` IN (214544,214545,214546) AND `DifficultyID` = 0;
DELETE FROM `creature` WHERE `guid` BETWEEN 99800086 AND 99800088;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`MovementType`) VALUES
(99800086,214544,2552,0,0,'0',0,0,0,441.108,-2730.26,20.7563,4.40598,300,0,0),
(99800087,214545,2552,0,0,'0',0,0,0,363.303,-2553.95,2.4489,1.61304,300,0,0),
(99800088,214546,2552,0,0,'0',0,0,0,309.058,-2724.62,6.63116,0.402282,300,0,0);
