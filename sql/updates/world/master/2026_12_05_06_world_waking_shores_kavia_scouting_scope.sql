-- Best Plans and Intentions (66048), Talonstalker Kavia on the cliff west of the Obsidian Bulwark.
-- Objective 427191 (hidden, kill credit 189532) is credited by Kavia's gossip option 54996 "What have you observed?"
-- of menu 28215. The Scouting Scope (376824) is a spellcaster whose PlayerCondition 98497 requires quest 66048 in
-- the log and objective 427191 complete; its spell 309772 gives kill credit 189507, objective 427170
-- "Talonstalker Kavia consulted".
--
-- Positions from the LoreWalker TDB (creature 40143092, gameobject 710000000736). Adapted, not copied:
--   LoreWalker spawns entry 190899 at the cliff; the quest's credit entry and the guide's talk target are 189507,
--   which is spawned here instead (190899 stays the Kavia of the later Waking Shores spawns);
--   guids 99467009 and 99470028, which no other migration uses; VerifiedBuild 0.
DELETE FROM `creature` WHERE `guid`=99467009;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99467009,189507,2444,13644,13739,'0',0,0,0,-1,0,0,1685.94,1279.44,186.549,4.05344,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0); -- Talonstalker Kavia

DELETE FROM `gameobject` WHERE `guid`=99470028;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99470028,376824,2444,13644,13739,'0',0,0,0,-1,1684.46,1287.25,185.783,4.39517,0,0,-0.809916,0.586545,7200,255,1,'',NULL,0); -- Scouting Scope

-- Kavia offers gossip menu 28215 (LoreWalker menu and npc_text 724007, broadcast text 221041).
UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry`=189507;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=189507;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(189507,28215,0);

DELETE FROM `npc_text` WHERE `ID`=724007;
INSERT INTO `npc_text` (`ID`,`Probability0`,`Probability1`,`Probability2`,`Probability3`,`Probability4`,`Probability5`,`Probability6`,`Probability7`,`BroadcastTextID0`,`BroadcastTextID1`,`BroadcastTextID2`,`BroadcastTextID3`,`BroadcastTextID4`,`BroadcastTextID5`,`BroadcastTextID6`,`BroadcastTextID7`,`VerifiedBuild`) VALUES
(724007,1,0,0,0,0,0,0,0,221041,0,0,0,0,0,0,0,0);

DELETE FROM `gossip_menu` WHERE `MenuID`=28215;
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES
(28215,724007,0);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=28215;
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(28215,54996,0,0,'What have you observed?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0);

-- The option shows while Best Plans and Intentions is in the quest log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28215 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,28215,0,0,0,47,0,66048,8,0,0,0,0,'','Talonstalker Kavia - show gossip option 54996 while quest 66048 is incomplete');

DELETE FROM `smart_scripts` WHERE `entryorguid`=189507 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(189507,0,0,1,62,0,100,0,28215,0,0,0,0,33,189532,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Talonstalker Kavia - On gossip option 0 of menu 28215 selected - Give kill credit Kill Credit (189532)'),
(189507,0,1,0,61,0,100,0,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Talonstalker Kavia - Linked - Close gossip');

-- Fao the Relentless: objective 427847 (hidden, kill credit 190557) is credited by his gossip option 55311
-- "Might we review the battle plans?" of menu 28010; objective 427169 "Fao the Relentless consulted" (kill credit
-- 186331) by using the Blacktalon Battle Plans (377111) in his tent, whose spell 372265 forces Review Battle Plan
-- 372271, a dummy effect; the kill credit is Review Battle Plan 372292, cast by the user. The plans' position is the LoreWalker TDB's (gameobject 710000000733), guid 99470029.
DELETE FROM `gameobject` WHERE `guid`=99470029;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99470029,377111,2444,13644,13739,'0',0,0,0,-1,1858.16,1272.15,189.744,5.6509,0,0,-0.310905,0.950441,7200,255,1,'',NULL,0); -- Blacktalon Battle Plans

DELETE FROM `smart_scripts` WHERE `entryorguid`=186331 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(186331,0,0,1,62,0,100,0,28010,0,0,0,0,33,190557,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Fao the Relentless - On gossip option 0 of menu 28010 selected - Give kill credit Kill Credit (190557)'),
(186331,0,1,0,61,0,100,0,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Fao the Relentless - Linked - Close gossip');

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=377111;
DELETE FROM `smart_scripts` WHERE `entryorguid`=377111 AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(377111,1,0,0,64,0,100,0,0,0,0,0,0,85,372292,2,0,0,0,0,7,0,0,0,0,0,0,0,0,'Blacktalon Battle Plans - On use - Invoker casts Review Battle Plan (372292), kill credit Fao the Relentless (186331)');
