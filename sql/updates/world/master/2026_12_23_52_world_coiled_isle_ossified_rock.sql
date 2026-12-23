-- The Ossified Rock of Prey: Something for Astalor: a use credits the investigation and the hidden relic credit.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI', `ScriptName`='' WHERE `entry`=9121378;
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=9121378;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(9121378,1,0,1,'',64,0,100,0,0,0,0,0,0,'',33,265318,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Ossified Rock - On Gossip Hello - Quest Credit ''Mysterious rock investigated'''),
(9121378,1,1,0,'',61,0,100,0,0,0,0,0,0,'',33,265323,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Ossified Rock - On Link - Quest Credit ''ossified relic stealth credit''');
