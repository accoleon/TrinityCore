-- Funeral Boat: the hello credits the offerings-placed objective, and only to a player who has collected all the offerings.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=192008;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 192008, 0, 0, 48, 0, 428641, 0, 4, '', 'Funeral Boat - hello credits only a player who has collected all the funeral offerings');

DELETE FROM `smart_scripts` WHERE `entryorguid`=192008 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(192008, 0, 0, 0, 64, 33, 192001, 7, 'On player opened gossip - Give kill credit to the offerings placed objective');
