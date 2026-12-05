-- Heir Apparent (quest 66779), the Obsidian Throne, The Waking Shores. Objective 428076 "Speak with Baskilan" is
-- creature credit 190844. Baskilan 188158 had no AIName, no script and no gossip menu, so speaking to him credited
-- nothing. His gossip hello now gives 190844 to the player while 66779 is taken. Archivist Edress 193456 row 100
-- gave the same 190844 to anyone who talked to her; her own objective 428078 is 190845 (row 101), so row 100 goes.
-- Gossip menus 28340 (Baskilan) and 28627 (Edress) and their texts are LoreWalker's.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=188158;
DELETE FROM `smart_scripts` WHERE `entryorguid`=188158 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(188158,0,0,0,64,0,100,0,0,0,0,0,0,33,190844,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Baskilan - On gossip hello - Give kill credit Speak with Baskilan (190844)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=188158 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,188158,0,0,9,0,66779,0,0,0,0,0,'','Baskilan - credit 190844 only while Heir Apparent is taken');

DELETE FROM `smart_scripts` WHERE `entryorguid`=193456 AND `source_type`=0 AND `id`=100;

DELETE FROM `npc_text` WHERE `ID` IN (16777375,16777377);
INSERT INTO `npc_text` (`ID`,`Probability0`,`Probability1`,`Probability2`,`Probability3`,`Probability4`,`Probability5`,`Probability6`,`Probability7`,`BroadcastTextID0`,`BroadcastTextID1`,`BroadcastTextID2`,`BroadcastTextID3`,`BroadcastTextID4`,`BroadcastTextID5`,`BroadcastTextID6`,`BroadcastTextID7`,`VerifiedBuild`) VALUES
(16777375,1,0,0,0,0,0,0,0,222462,0,0,0,0,0,0,0,48676),
(16777377,1,0,0,0,0,0,0,0,224532,0,0,0,0,0,0,0,48676);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (28340,28627);
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES
(28340,16777375,52301),
(28627,16777377,52301);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (28340,28627);
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(28340,0,0,0,'What can you tell me about Sabellian?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,46879),
(28340,55359,1,0,'What have you found here?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,51536),
(28627,0,0,0,'What can you tell me about Sabellian?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,46879),
(28627,0,1,0,'What can you tell me about Wrathion?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,46879);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (188158,193456);
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(188158,28340,52301),
(193456,28627,52301);
