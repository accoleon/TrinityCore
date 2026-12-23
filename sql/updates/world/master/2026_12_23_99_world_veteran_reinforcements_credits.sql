-- A wounded ally healed by a quest item: the item's spell only heals, so the hit gives the kill credit to the
-- caster once per spawn, and the healed creature leaves and respawns.

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 190771;

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 190771;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190771, 0, 0, 1, '', 8, 0, 100, 1, 375881, 0, 0, 0, 0, '', 33, 190771, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Ruby Culler - On heal item hit - kill credit to the invoker, once per spawn'),
(190771, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 2000, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Injured Ruby Culler - Linked - despawn and respawn');

-- An objective to reach an outpost, credited by the creature that waits there: a player who comes within its sight
-- gets the credit, so the quest is complete before its turn-in. Opening its gossip gives the credit too.

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 190155 AND `id` = 2;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190155, 0, 2, 0, '', 10, 0, 100, 0, 1, 20, 0, 0, 1, '', 33, 190155, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Caretaker Azkra - Player in line of sight out of combat - arrival credit to the invoker');
