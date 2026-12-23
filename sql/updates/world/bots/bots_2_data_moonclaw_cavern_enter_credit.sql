-- Moonclaw Cavern (Val'sharah): the kill credit creature at the cavern's mouth credits each player who comes within
-- 12 yd of it in line of sight. The event has no cooldown: every player of a group entering together is credited, and
-- the kill credit itself counts only for a player whose open quest objective names the creature.
-- The creature is an invisible trigger: it is neither attackable nor selectable.

UPDATE `creature_template` SET `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry`=99074;

DELETE FROM `smart_scripts` WHERE `entryorguid`=99074 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99074, 0, 0, 0, 10, 1, 12, 1, 33, 99074, 7, 'Player in line of sight (12 yd) - Give kill credit (Enter Moonclaw Cavern)');
