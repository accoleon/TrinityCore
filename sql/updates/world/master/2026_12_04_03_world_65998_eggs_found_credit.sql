-- Future of the Flights (65998): "Infused dragon eggs found" (objective 427477, Kill Credit: Find Eggs [DNT] 191884) is
-- given by coming close to the Ruby Dragon Eggs, which break open into Infused Ruby Whelplings (186822). The
-- whelpling objective (427478) is SEQUENCED after it, so no whelpling kill counts until 191884 is credited, and
-- nothing on this server gave that credit. The eggs (191904) and the whelplings standing at the egg clutches credit
-- 191884 to a player holding the quest who comes within line of sight of them.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (191904,186822) AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(191904,0,0,0,10,0,100,0,2,15,1000,1000,1,33,191884,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Ruby Dragon Eggs - OOC LOS player 15 yd - Kill Credit: Find Eggs 191884 (quest 65998)'),
(186822,0,0,0,10,0,100,0,0,30,1000,1000,1,33,191884,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Infused Ruby Whelpling - OOC LOS hostile player 30 yd - Kill Credit: Find Eggs 191884 (quest 65998)');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (191904,186822);

-- Only a player with 65998 in the log takes the credit.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (191904,186822) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,191904,0,0,9,0,65998,0,0,0,0,0,'','Ruby Dragon Eggs - LOS credit only while quest 65998 is taken'),
(22,1,186822,0,0,9,0,65998,0,0,0,0,0,'','Infused Ruby Whelpling - LOS credit only while quest 65998 is taken');

-- Ruby Dragon Eggs stand at every egg clutch of the quest, not only at the first one (4051,160): the guide's
-- "Run next to the Ruby Dragon Eggs |q 65998/1 |goto 55.18,22.72" point is the third clutch (4164,252), and the
-- whelplings there are the quest's kill targets, so once they are killed nothing at that point gives the credit.
DELETE FROM `creature` WHERE `guid` IN (99465998,99465999);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99465998,191904,2444,13644,0,'0',0,0,0,-1,0,0,4116.4,108.6,42.7,1.94136,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),
(99465999,191904,2444,13644,0,'0',0,0,0,-1,0,0,4164.2,252.5,41.2,1.94136,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0);
