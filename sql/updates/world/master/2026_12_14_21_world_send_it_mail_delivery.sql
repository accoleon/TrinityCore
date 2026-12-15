-- Send It!: the Supply Portal's "I'm ready to deliver mail!" option starts the delivery (its kill credit and the
-- Delivering mail! aura, whose override bar holds Throw Mail); a Kirin Tor Apprentice hit by Throw Mail's missile
-- counts one package. Opening an apprentice's gossip credits nothing.

-- Supply Portal gossip option, shown while the quest's start-delivery objective is not credited
DELETE FROM `gossip_menu_option` WHERE `MenuID`=4107 AND `OptionID`=1;
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(4107,55697,1,0,'I''m ready to deliver mail!',0,0,0,0,0,NULL,0,0,NULL,0,NULL,NULL,0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=4107 AND `SourceEntry`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,4107,1,0,0,48,0,429195,0,0,0,0,0,'','Supply Portal - show "I''m ready to deliver mail!" while Send It! objective Start delivering mail is 0');

-- Supply Portal: the option credits the start of the delivery and puts Delivering mail! on the player
DELETE FROM `smart_scripts` WHERE `entryorguid`=188915 AND `source_type`=0 AND `id` IN (1,2,3);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(188915,0,1,2,62,0,100,0,4107,1,0,0,0,33,190082,0,0,0,0,0,7,0,0,0,0,0,0,0,'Supply Portal - On gossip option 1 selected - Quest credit ''Start delivering mail'''),
(188915,0,2,3,61,0,100,0,0,0,0,0,0,85,373488,2,0,0,0,0,7,0,0,0,0,0,0,0,'Supply Portal - Linked - Invoker cast ''Delivering mail!'''),
(188915,0,3,0,61,0,100,0,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Supply Portal - Linked - Close gossip');

-- Kirin Tor Apprentice: a package lands on the Hit By Mail missile, not on opening its gossip
DELETE FROM `smart_scripts` WHERE `entryorguid`=189241 AND `source_type`=0 AND `id` IN (0,101,102);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(189241,0,0,0,8,0,100,0,384039,0,0,0,0,33,189241,0,0,0,0,0,7,0,0,0,0,0,0,0,'Kirin Tor Apprentice - On spell hit ''Hit By Mail [DNT]'' - Quest credit ''Packages Delivered''');

-- Throw Mail and its Hit By Mail missile land on Kirin Tor Apprentices only
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (373444,384039);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,373444,0,0,31,0,3,189241,0,0,0,0,'','Throw Mail - target Kirin Tor Apprentice'),
(13,1,384039,0,0,31,0,3,189241,0,0,0,0,'','Hit By Mail [DNT] - target Kirin Tor Apprentice');
