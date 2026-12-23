-- A wounded ally healed by a quest item: the item's spell only heals, so the hit gives the kill credit to the
-- caster once per spawn, and the healed creature leaves and respawns.
-- An objective to reach an outpost, credited by the creature that waits there: a player who comes within its sight
-- gets the credit, so the quest is complete before its turn-in. Opening its gossip gives the credit too.

UPDATE `creature_template` SET `faction`=3276, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=190771;

DELETE FROM `smart_scripts` WHERE `entryorguid`=190771 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=190155 AND `source_type`=0 AND `id`=2 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(190155, 0, 2, 0, 10, 0, 1, 20, 1, 33, 190155, 0, 7, 'Caretaker Azkra - Player in line of sight out of combat - arrival credit to the invoker'),
(190771, 0, 0, 1, 8, 1, 375881, 0, 0, 33, 190771, 0, 7, 'Injured Ruby Culler - On heal item hit - kill credit to the invoker, once per spawn'),
(190771, 0, 1, 0, 61, 0, 0, 0, 0, 41, 2000, 30, 1, 'Injured Ruby Culler - Linked - despawn and respawn');
