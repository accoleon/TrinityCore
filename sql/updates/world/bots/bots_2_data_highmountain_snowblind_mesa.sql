-- Snowblind Mesa.
-- 39776: the extra action button Call the Rivermane (195149, granted by 195150 while the quest is incomplete) sends event 47246:
-- Naxa (99217) loses the protection she holds. She has it again after a respawn. 39780: Mayla Highmountain's arrival credit;
-- its radius is a reconstruction.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (97352);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (97352);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(97352, 0, 0, 0, 10, 1, 15, 0, 0, 1, 33, 97352, 0, 7, 0, 0, 'Player in line of sight (15 yd) - Quest credit: Meet with Mayla Highmountain');

DELETE FROM `spell_area` WHERE `spell`=195150;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(195150, 7800, 39776, 0, 0, 0, 2, 3, 8, 0);

DELETE FROM `event_script_names` WHERE `Id`=47246;
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(47246, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE `source_type`=3 AND `entryorguid` IN (47246);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(47246, 3, 0, 1, 87, 0, 0, 0, 0, 0, 146, 0, 0, 19, 99217, 80, 'Call the Rivermane - Naxa can be targeted'),
(47246, 3, 1, 0, 61, 0, 0, 0, 0, 0, 144, 0, 0, 19, 99217, 80, 'Call the Rivermane - Linked - Naxa can be attacked');
