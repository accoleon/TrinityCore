-- The Venomous Abyss: The Coiled Altar (DungeonEncounter 3429) and Ula'tek (3492) run their own scripts. Zul'jan and Hex
-- Lord Malacrass share boss_coiled_altar, which reads the creature entry. Gore Rattle (259555), Ula'tek's tail, is the
-- second creature of encounter 3492 and is placed beside Ula'tek; the scripted adds are hostile.
UPDATE `creature_template` SET `ScriptName`='boss_coiled_altar' WHERE `entry` IN (257911,259854);
UPDATE `creature_template` SET `ScriptName`='boss_ulatek' WHERE `entry`=268956;
UPDATE `creature_template` SET `ScriptName`='boss_gore_rattle', `faction`=16 WHERE `entry`=259555;
UPDATE `creature_template` SET `ScriptName`='npc_venomous_abyss_timed_add', `faction`=16
  WHERE `entry` IN (260474,261218,267679,268164,264045,263535,261915,269200);

DELETE FROM `creature` WHERE `guid`=99401979;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 99401979,259555,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,0,`equipment_id`,1627.32,10.0,385.629,3.10693,604800,0,0,NULL,0,0,0,0,0,'',NULL,0
FROM `creature` WHERE `guid`=99401965;
