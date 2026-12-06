-- Making Introductions (quest 65801), Ohn'ahran Plains. Objectives: Ohn Seshteng 184595 (423447), Aru and Belika
-- 186176 (423448), Beastmaster Nuqut 186183 (423460). Nuqut had no spawn, AIName or script; Aru, Belika and
-- Ohn Seshteng were not spawned at the camp by the quest giver and Aru/Belika carried no gossip flag.
-- LoreWalker's spawns (phase 0), Nuqut's SmartAI hello credit and stable master gossip menu 9821 are copied;
-- the credit fires only while 65801 is taken.
UPDATE `creature_template` SET `AIName`='SmartAI', `npcflag`=4194435 WHERE `entry`=186183;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry` IN (186175,186176);
UPDATE `creature_template` SET `npcflag`=3 WHERE `entry`=184595;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=186183;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(186183,9821,47936);

DELETE FROM `creature` WHERE `guid` IN (99467466, 99467467, 99467468);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99467466, 186183, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 1, 115.877, 463.845, 351.358, 2.92408, 120, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99467467, 184595, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 1, 372.723, 340.173, 355.812, 2.83508, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0),
(99467468, 186176, 2444, 0, 0, '0', 0, 0, 0, -1, 0, 1, 79.8515, 327.749, 348.844, 3.19479, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

DELETE FROM `smart_scripts` WHERE `entryorguid`=186183 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(186183,0,0,0,64,0,100,0,0,0,0,0,0,33,186183,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Beastmaster Nuqut - On gossip hello - Give kill credit Beastmaster Nuqut (186183)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=186183 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,186183,0,0,9,0,65801,0,0,0,0,0,'','Beastmaster Nuqut - credit 186183 only while Making Introductions is taken');
