-- Funeral Boat: the hello credits the offerings-placed objective, and only to a player who has collected all the offerings.
UPDATE `smart_scripts` SET `action_type`=33,`action_param1`=192001,`action_param2`=0,`action_param3`=0,
 `comment`='On player opened gossip - Give kill credit to the offerings placed objective'
 WHERE `entryorguid`=192008 AND `source_type`=0 AND `id`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=192008 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(22,1,192008,0,0,48,0,428641,0,4,'',0,0,0,'','Funeral Boat - hello credits only a player who has collected all the funeral offerings');
