-- The opening of the campaign The Curse of Ula'tek: The Preparations Are Complete (92897) and Hagar's Invitation (92895).
-- Both ask for the completed Midnight campaign (90806): Campaign.db2 324 and the Adventure Guide's entry of 92897
-- (AdventureJournal.db2 890, PlayerCondition 160962) do, and the Rootway to Harandar opens only after Harandar's own
-- campaign (PlayerCondition 148339: Rise of the Haranir 86898 taken or completed, or Looming Shadows 91084 completed).
-- Take the Rootway to Harandar (credit 256649) comes with the rootway's own spell: 1227931 triggers 1269493.
-- Arrive at the meeting (credit 254857): walking up to the Orweyna who ends the quest. The 20 yards are an estimate.

DELETE FROM `quest_template_addon` WHERE `ID` IN (92895, 92897);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(92895, 90806),
(92897, 90806);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `SourceEntry`=-99482816;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, -99482816, 0, 0, 47, 0, 92895, 8, 0, '', 'Orweyna - arrival credit only while Hagar''s Invitation is incomplete');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=253654;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=-99482816;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(-99482816, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 254857, 7, 'Orweyna - A player on the quest within 20 yd - Arrival credit');
