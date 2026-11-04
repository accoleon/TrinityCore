-- Gilneas: quest 14222 "Last Stand" and the Duskhaven hand-off to 14375 "Last Chance at Humanity".
--
-- Lord Darius Crowley 35566 (the 14222 ender) casts Last Stand Complete 72799 on the player at the
-- turn-in: 72788 teleports to Duskhaven (spell_target_position row present), binds there and teaches
-- the Worgen racials and Darkflight (RoleplayCore npc_lord_darius_crowley_35566::OnQuestReward).
UPDATE `creature_template` SET `ScriptName`='npc_lord_darius_crowley_last_stand' WHERE `entry`=35566;

-- Northgate Rebel 41015 (phase 179, 14222's area) fights the Frenzied Stalkers 35627 the quest asks
-- for (LoA-Pandaria v1.0.4 SmartAI 41015 id 0: Out of Combat every 2 s - Attack Frenzied Stalker).
-- The LoA row targets CREATURE_RANGE with max distance 0; this row uses CLOSEST_CREATURE within
-- 40 yd, the span of the rebels' and stalkers' spawns at the cathedral (derived).
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=41015;
DELETE FROM `smart_scripts` WHERE `entryorguid`=41015 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(41015,0,0,0,'',1,0,100,0,0,0,2000,2000,0,'',49,0,0,0,0,0,0,0,NULL,19,35627,40,0,0,NULL,0,0,0,0,'Northgate Rebel - Out of Combat - Attack Frenzied Stalker');

-- King Genn Greymane 36332, giver and ender of 14375 in Duskhaven, has no spawn; LoA-Pandaria v1.0.4
-- spawns him at Duskhaven (creature 375757, map 654 zone 4714 area 4786, phaseMask 1|4096: always visible).
DELETE FROM `creature` WHERE `id`=36332 AND `map`=654 AND ABS(`position_x`+1820.89)<0.1 AND ABS(`position_y`-2292.93)<0.1;
SET @CGUID := (SELECT MAX(`guid`)+1 FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@CGUID,36332,654,4714,4786,'0',0,0,0,-1,0,0,-1820.89,2292.93,42.1128,0.334925,300,0,0,100,0,NULL,NULL,NULL,NULL,'',NULL,0);
