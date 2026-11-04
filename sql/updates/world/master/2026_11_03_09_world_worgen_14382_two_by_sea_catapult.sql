-- Quest 14382 "Two By Sea" (Worgen starter, map 654, Duskhaven): the Forsaken Catapults 36283 carry the player onto
-- the Forsaken ships, where Captain Anson 36397 and Captain Morris 36399 (the objectives) stand below deck.
--
-- Before: catapult 36283 was faction 1735 with unit_flags 33554688 (NOT_SELECTABLE | IMMUNE_TO_PC), so its spellclick
-- 69434 could never be used; it had no vehicle accessory and its Launch 68659 no script.
--
-- Source: LoA-Pandaria-Playerbots sql/updates/world/2026_10_04_30_world_worgen_two_by_sea_catapult.sql:31-41
-- (MoP 5.4.8 world data):
--   * creature_template 36283: faction 35, unit_flags 16384;
--   * vehicle_template_accessory 36283 -> 36292 Forsaken Machinist, seat 0, minion 1, summontype 6, 30000 ms;
--   * spell_script_names 68659 -> spell_ioc_launch.
-- 12.x DB2 check (dev-tools/wowdb2):
--   * SpellEffect 68659: EFFECT_0 DUMMY (3) at TARGET_DEST_TRAJ (89); EFFECT_1 FORCE_CAST (140) of 96114 on
--     TARGET_UNIT_PASSENGER_0 (96). Isle of Conquest 66218 (spell_ioc_launch) has the same two effects (66224 on 96).
--   * 96114: CONTROL_VEHICLE (236) basepoints 2 on TARGET_UNIT_VEHICLE (94) - the seat change to seat index 1.
--   * SpellMisc 68659 RangeIndex 13 (anywhere).
--   * Vehicle 516 seats 5887 / 5888 / 5889: seat 0 is the controlling seat (CAN_CONTROL 0x800) and is
--     PASSENGER_NOT_SELECTABLE (0x100000); seat 1 (5888) is the launch seat.
--   * SpellEffect 69434 (the spellclick): CONTROL_VEHICLE basepoints 1 - seat index 0, the machinist's seat.
--   * FactionTemplate 83 (Forsaken Machinist 36292): EnemyGroup 2 (Alliance).
-- LoA's duplicate machinist spawn deletes have nothing to delete here (no creature row has id 36292).
--
-- The machinist sits in the clicked seat and, seated, cannot be selected (seat flag 0x100000), so the guide's
-- "kill Forsaken Machinist##36292, clicknpc Forsaken Catapult##36283" needs him out of the seat. He leaves it when a
-- hostile player comes within 7 yd: RoleplayCore src/server/scripts/CoreExtended/EasternKingdoms/Gilneas/
-- zone_duskhaven.cpp:1153-1162 (npc_forsaken_catapult_36283, EVENT_CHECK_PLAYER: SelectNearestPlayer(7.0f) ->
-- the machinist ExitVehicle, re-checked every 1000 ms). Ported as the machinist's SmartAI: OOC_LOS hostile, 7 yd,
-- players only, 1000 ms cooldown -> SMART_ACTION_EXIT_VEHICLE (157) on self.

UPDATE `creature_template` SET `faction` = 35, `unit_flags` = 16384 WHERE `entry` = 36283;

DELETE FROM `vehicle_template_accessory` WHERE `entry` = 36283;
INSERT INTO `vehicle_template_accessory` (`entry`, `accessory_entry`, `seat_id`, `minion`, `description`, `summontype`, `summontimer`) VALUES
(36283, 36292, 0, 1, 'Forsaken Catapult - Forsaken Machinist', 6, 30000);

DELETE FROM `spell_script_names` WHERE `spell_id` = 68659 AND `ScriptName` = 'spell_ioc_launch';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(68659, 'spell_ioc_launch');

UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 36292;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 36292 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
    `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`,
    `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`,
    `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(36292, 0, 0, 0, 10, 0, 100, 0, 0, 7, 1000, 1000, 1, 157, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
 'Forsaken Machinist - OOC LoS hostile player within 7 yd - Exit Vehicle (leaves the catapult seat)');
