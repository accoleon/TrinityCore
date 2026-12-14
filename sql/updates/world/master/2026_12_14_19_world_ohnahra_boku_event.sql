-- Oh No, Ohn'ahra!: Boku's rune-dispelling event and the Ohn'ahra freed credit
-- A player on the quest who comes into sight of the restrained Ohn'ahra, with no Boku of the event near, is
-- credited as arrived and gets a personal Boku. Boku runs to the binding runes (Boku in place) and dispels
-- three runes at timed stages (kill credits A, B, C). The quest script grants Ohn'ahra freed once the three
-- runes are down and the protection bar is full.

SET @OHNAHRA := 194796;
SET @BOKU := 195745;

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (@OHNAHRA, @BOKU);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND ((`entryorguid`=@OHNAHRA AND `id`=1) OR `entryorguid`=@BOKU);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(@OHNAHRA,0,1,2,'',10,0,100,0,1,40,10000,10000,1,'',33,192336,0,0,0,0,0,0,'',7,0,0,0,0,'',0,0,0,0,'Ohn''ahra - On player on Oh No, Ohn''ahra! in sight - Kill credit Player Arrives'),
(@OHNAHRA,0,2,0,'',61,0,100,0,0,0,0,0,0,'',12,@BOKU,3,600000,0,3,0,0,'',8,0,0,0,0,'',-1838.53,2218.12,652.96,2.11867,'Ohn''ahra - On link - Summon personal Initiate Boku'),
(@BOKU,0,0,0,'',54,0,100,0,0,0,0,0,0,'',42,1,0,0,0,0,0,0,'',1,0,0,0,0,'',0,0,0,0,'Initiate Boku - On just summoned - Set invincibility at 1 HP'),
(@BOKU,0,1,0,'',54,0,100,0,0,0,0,0,0,'',69,1,0,0,0,0,0,0,'',8,0,0,0,0,'',-1832.0,2238.5,650.3,0,'Initiate Boku - On just summoned - Run to the binding runes'),
(@BOKU,0,2,0,'',34,0,100,0,8,1,0,0,0,'',33,192233,0,0,0,0,0,0,'',23,0,0,0,0,'',0,0,0,0,'Initiate Boku - On reached the binding runes - Kill credit Boku in Place to summoner'),
(@BOKU,0,3,0,'',34,0,100,0,8,1,0,0,0,'',67,1,40000,40000,0,0,100,0,'',1,0,0,0,0,'',0,0,0,0,'Initiate Boku - On reached the binding runes - Start first rune'),
(@BOKU,0,4,0,'',34,0,100,0,8,1,0,0,0,'',67,2,80000,80000,0,0,100,0,'',1,0,0,0,0,'',0,0,0,0,'Initiate Boku - On reached the binding runes - Start second rune'),
(@BOKU,0,5,0,'',34,0,100,0,8,1,0,0,0,'',67,3,160000,160000,0,0,100,0,'',1,0,0,0,0,'',0,0,0,0,'Initiate Boku - On reached the binding runes - Start third rune'),
(@BOKU,0,6,0,'',59,0,100,0,1,0,0,0,0,'',33,195657,0,0,0,0,0,0,'',23,0,0,0,0,'',0,0,0,0,'Initiate Boku - On first rune dispelled - Kill credit A to summoner'),
(@BOKU,0,7,0,'',59,0,100,0,2,0,0,0,0,'',33,195681,0,0,0,0,0,0,'',23,0,0,0,0,'',0,0,0,0,'Initiate Boku - On second rune dispelled - Kill credit B to summoner'),
(@BOKU,0,8,0,'',59,0,100,0,3,0,0,0,0,'',33,195682,0,0,0,0,0,0,'',23,0,0,0,0,'',0,0,0,0,'Initiate Boku - On third rune dispelled - Kill credit C to summoner');

-- Ohn'ahra starts the event for a player on the quest without Ohn'ahra freed and with no event Boku near.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=2 AND `SourceEntry`=@OHNAHRA AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,2,@OHNAHRA,0,0,9,0,66258,0,0,'',0,0,0,'','Ohn''ahra - Boku event - invoker is on Oh No, Ohn''ahra!'),
(22,2,@OHNAHRA,0,0,48,0,430830,0,0,'',0,0,0,'','Ohn''ahra - Boku event - invoker has not freed Ohn''ahra'),
(22,2,@OHNAHRA,0,0,29,0,@BOKU,100,0,'',1,0,0,'','Ohn''ahra - Boku event - no event Boku near the invoker');

INSERT INTO `quest_template_addon` (`ID`,`ScriptName`) VALUES (66258,'quest_oh_no_ohnahra')
ON DUPLICATE KEY UPDATE `ScriptName`='quest_oh_no_ohnahra';
