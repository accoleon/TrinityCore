--
-- Moonclaw Cavern (Val'sharah): the kill credit creature at the cavern's mouth credits each player who comes within
-- 12 yd of it in line of sight. The event has no cooldown: every player of a group entering together is credited, and
-- the kill credit itself counts only for a player whose open quest objective names the creature.
-- The creature is an invisible trigger: it is neither attackable nor selectable.
--
UPDATE `creature_template` SET `AIName` = 'SmartAI', `flags_extra` = `flags_extra` | 128, `unit_flags` = `unit_flags` | 33554944 WHERE `entry` = 99074;

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 99074;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `comment`) VALUES
(99074, 0, 0, 0, 10, 0, 100, 0, 1, 12, 0, 0, 1, 33, 99074, 0, 0, 7, 'Player in line of sight (12 yd) - Give kill credit (Enter Moonclaw Cavern)');
