-- Quest 27003 'Easy Money': accepting it at Adarrah 44833 (Thistleshrub Valley) grants the
-- objective 266508 'Caravan Escorted' (the player casts spell 89694 'Kill Credit' on itself, KILL_CREDIT 44833) and teleports the player to
-- Adarrah 46873 in Uldum, where the quest is turned in. The retail camel ride (Lady Humps 46517,
-- Adarrah's Camel 46532/46546) is not scripted.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=44833;
DELETE FROM `smart_scripts` WHERE `entryorguid`=44833 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(44833,0,0,1,'',19,0,100,0,27003,0,0,0,0,'',85,89694,2,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Adarrah - On Quest ''Easy Money'' Accepted - Invoker Casts ''Kill Credit'' on Self'),
(44833,0,1,0,'',61,0,100,0,0,0,0,0,0,'',62,1,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,-10993.9,-1253.0,13.2,1.571,'Adarrah - Linked - Teleport Invoker to Adarrah 46873 (Uldum)');
