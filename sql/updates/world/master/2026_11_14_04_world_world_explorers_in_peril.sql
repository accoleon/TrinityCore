-- Quest 70122 "Explorers in Peril": rib cage goober (Cogcatcher), spellclick Rellid and Lockeye, ender Toddy Whiskers.
DELETE FROM `gameobject` WHERE `guid` = 99307660;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99307660,379137,2444,0,0,'0',0,0,0,-1,3585.1,-2012.1,10.2,0,0,0,0,1,60,255,1,'',NULL,0);

DELETE FROM `creature` WHERE `guid` IN (99307661,99307662,99307663);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99307661,189053,2444,0,0,'0',0,0,0,-1,0,0,3585.1,-2012.1,10.2,0,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),
(99307662,189055,2444,0,0,'0',0,0,0,-1,0,0,3495.91,-1994.78,25.6242,3.83499,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),
(99307663,189052,2444,0,0,'0',0,0,0,-1,0,0,3492.6,-1693.6,12.81,0,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN (189055,189052);

-- cast_flags 3 = clicker is caster and target (the kill-credit effect targets its caster)
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (189055,189052);
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(189055,383056,3,0),
(189052,383054,3,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (189055,189052);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(18,189055,383056,0,0,9,0,70122,0,0,'',0,0,0,'','Required quest 70122 taken for spellclick'),
(18,189052,383054,0,0,9,0,70122,0,0,'',0,0,0,'','Required quest 70122 taken for spellclick');

DELETE FROM `creature_questender` WHERE `id` = 187251 AND `quest` = 70122;
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (187251,70122);
