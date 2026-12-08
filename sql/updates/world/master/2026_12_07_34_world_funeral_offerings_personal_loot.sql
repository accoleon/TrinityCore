-- Funeral offerings (Stone Sculpture, Ornamented Shield, Decorated Teapot, Handcrafted Boat): each chest is personal loot,
-- so every player loots its own offering once, and the opening credits one offering to a player who has not yet looted it.

-- The shared chest loot is cleared so the personal loot id is the one used.
UPDATE `gameobject_template` SET `Data1`=0, `AIName`='SmartGameObjectAI', `ScriptName`='' WHERE `entry` IN (377472,377475,377477,377478);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (377472,377475,377477,377478,111683,111687,111688,111689);
INSERT INTO `gameobject_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(111683,0,194115,100,1,1,0,1,1,'Stone Sculpture'),
(111687,0,194119,100,1,1,0,1,1,'Ornamented Shield'),
(111688,0,194120,100,1,1,0,1,1,'Decorated Teapot'),
(111689,0,194121,100,1,1,0,1,1,'Handcrafted Boat');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (377472,377475,377477,377478) AND `source_type`=1;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(377472,1,0,0,'',64,0,100,0,1,0,0,0,0,'',33,191822,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Stone Sculpture - On opened - Give funeral offering kill credit'),
(377475,1,0,0,'',64,0,100,0,1,0,0,0,0,'',33,191822,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Ornamented Shield - On opened - Give funeral offering kill credit'),
(377477,1,0,0,'',64,0,100,0,1,0,0,0,0,'',33,191822,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Decorated Teapot - On opened - Give funeral offering kill credit'),
(377478,1,0,0,'',64,0,100,0,1,0,0,0,0,'',33,191822,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Handcrafted Boat - On opened - Give funeral offering kill credit');

-- The credit goes only to a player whose hidden objective for that offering's item is still at 0.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (377472,377475,377477,377478) AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,377472,1,0,48,0,428642,0,0,'',0,0,0,'','Stone Sculpture - credits only a player who has not looted its offering'),
(22,1,377475,1,0,48,0,428654,0,0,'',0,0,0,'','Ornamented Shield - credits only a player who has not looted its offering'),
(22,1,377477,1,0,48,0,428655,0,0,'',0,0,0,'','Decorated Teapot - credits only a player who has not looted its offering'),
(22,1,377478,1,0,48,0,428656,0,0,'',0,0,0,'','Handcrafted Boat - credits only a player who has not looted its offering');
