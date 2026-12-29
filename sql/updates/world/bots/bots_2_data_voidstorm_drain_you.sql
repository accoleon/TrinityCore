-- Drain You (91885): the hidden objective for the voidwalker's first message (256093) is credited when the quest is taken.
-- The quest does not complete without it. Estimate: the moment of the credit.


DELETE FROM `quest_template_addon` WHERE `ID`=91885;
INSERT INTO `quest_template_addon` (`ID`, `ProvidedItemCount`, `ScriptName`) VALUES (91885, 1, 'SmartQuest');

DELETE FROM `smart_scripts` WHERE `source_type`=5 AND `entryorguid` IN (91885);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(91885, 5, 0, 0, 47, 0, 0, 0, 0, 0, 33, 256093, 0, 7, 0, 0, 0, 0, 'Drain You - On accepted - Credit the first message');
