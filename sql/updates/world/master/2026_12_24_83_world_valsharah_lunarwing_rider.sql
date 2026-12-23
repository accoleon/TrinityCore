-- A hostile mount that nobody can target carries its attackable rider: the rider fights and pays the kill credit, the
-- mount swings no melee and leaves once the seat empties. A gossip credit needs the gossip npc flag for the client to
-- reach the gossip hello script, and pays it through one kill credit action.

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 91355 AND `spell_id` = 46598;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(91355, 46598, 0, 0);

DELETE FROM `vehicle_template_accessory` WHERE `entry` = 91355 AND `seat_id` = 0;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`, `RideSpellID`) VALUES
(91355, 91354, 0, 0, 'Lunarwing - Thistleleaf Ruffian', 6, 30000, NULL);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 91354;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 93489;

DELETE FROM `smart_scripts` WHERE `entryorguid` = 91354 AND `source_type` = 0 AND `id` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(91354, 0, 0, 0, '', 6, 0, 100, 0, 33, 99008, 0, 1, 'Thistleleaf Ruffian - On Death - Kill Credit Tappers');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 91355 AND `source_type` = 0 AND `id` IN (0, 1, 101, 102);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(91355, 0, 0, 0, '', 4, 0, 100, 0, 20, 0, 0, 1, 'Lunarwing - On Aggro - Disable Melee'),
(91355, 0, 1, 0, '', 28, 0, 100, 0, 41, 2000, 0, 1, 'Lunarwing - On Passenger Removed - Despawn');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 93489 AND `source_type` = 0 AND `id` = 101;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(93489, 0, 101, 0, '', 64, 0, 100, 0, 33, 99008, 0, 7, 'Trapped Lunarwing - On Gossip Hello - Kill Credit Invoker');
