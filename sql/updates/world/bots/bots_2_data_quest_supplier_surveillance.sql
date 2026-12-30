-- Supplier Surveillance (87394): the third recorder starts a dialogue about the ship and its crew. It is not played; the ship counts as surveilled
-- as soon as that recorder is placed.

INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(87394, 'SmartQuest')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((87394, 5));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(87394, 5, 0, 0, 48, 460610, 0, 0, 0, 33, 242073, 0, 7, 0, 'Supplier Surveillance - Front Recorder Placed - Credit Ship Surveilled');
