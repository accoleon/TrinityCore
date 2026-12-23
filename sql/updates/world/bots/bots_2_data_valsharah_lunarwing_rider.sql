-- A hostile mount that nobody can target carries its attackable rider: the rider fights and pays the kill credit, the
-- mount swings no melee and leaves once the seat empties. A gossip credit needs the gossip npc flag for the client to
-- reach the gossip hello script, and pays it through one kill credit action.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=91354;
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=93489;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=91355;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(91355, 46598, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (91354, 91355);
DELETE FROM `smart_scripts` WHERE `entryorguid`=93489 AND `source_type`=0 AND `id`=101 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(91354, 0, 0, 0, 6, 33, 99008, 1, 'Thistleleaf Ruffian - On Death - Kill Credit Tappers'),
(91355, 0, 0, 0, 4, 20, 0, 1, 'Lunarwing - On Aggro - Disable Melee'),
(91355, 0, 1, 0, 28, 41, 2000, 1, 'Lunarwing - On Passenger Removed - Despawn'),
(93489, 0, 101, 0, 64, 33, 99008, 7, 'Trapped Lunarwing - On Gossip Hello - Kill Credit Invoker');

DELETE FROM `vehicle_template_accessory` WHERE `entry`=91355;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `description`) VALUES
(91355, 91354, 0, 'Lunarwing - Thistleleaf Ruffian');
