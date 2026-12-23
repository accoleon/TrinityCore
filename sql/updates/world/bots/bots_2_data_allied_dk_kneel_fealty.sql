-- Quest 58877 "Death's Power Grows" (allied race death knight starter, The Frozen Throne, map 2297):
-- its only objective is kill credit 162798 "Fealty sworn", given by kneeling (/kneel, text emote 59)
-- before The Lich King (163016). The creature had no AI, so nothing could credit it and every allied
-- death knight stopped at level 10.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=163016;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 163016, 0, 0, 9, 0, 58877, 0, 0, '', 'The Lich King - Kneel credit only while \'Death\'s Power Grows\' is in the log');

UPDATE `creature_template` SET `unit_flags2`=2048, `AIName`='SmartAI' WHERE `entry`=163016;

DELETE FROM `smart_scripts` WHERE `entryorguid`=163016 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(163016, 0, 0, 0, 22, 59, 1000, 1000, 33, 162798, 7, 'The Lich King - On Receive Emote Kneel - Quest Credit \'Death\'s Power Grows\'');
