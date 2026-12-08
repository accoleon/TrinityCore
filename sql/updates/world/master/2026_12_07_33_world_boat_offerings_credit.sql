-- Funeral Boat: placing the funeral offerings is credited through the placing spell, whose kill credit effect names the
-- offerings objective's credit creature. The hello only credits a player whose collected-offerings objective is complete.
UPDATE `smart_scripts` SET `action_type`=134,`action_param1`=376927,`action_param2`=2,`action_param3`=0,
 `comment`='On player opened gossip - Invoker casts the offerings placing spell, which credits the offerings placed objective'
 WHERE `entryorguid`=192008 AND `source_type`=0 AND `id`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=192008 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,192008,0,0,48,0,428641,0,4,'',0,0,0,'','Funeral Boat - hello credits only a player who has collected all the funeral offerings');
