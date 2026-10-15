--
-- Item 550: passenger (vendor) mounts are seated by Vehicle::InstallAccessory again. The core now installs a
-- player vehicle mount's accessories once the client has acked the vehicle id (Unit::Mount ->
-- WorldSession::HandleMoveSetVehicleRecAck), so the per-passenger SmartAI board workaround is obsolete.
--
-- Written to run on a DB that HAS the workaround (root local_sql_fixes 2026_09_26_03 / 2026_09_26_05) and on one
-- that does not; every statement is idempotent.
--
-- 1) the vehicles' spellclick rows point at a ride (CONTROL_VEHICLE) aura again: TDB's 61424 for both Traveler's
--    Tundra Mammoths and 122729 for the Grand Expedition Yak; Trader's Gilded Brutosaur gets the hardcoded ride
--    spell 46598 (its own spell 465235 is the MOUNTED aura, client data has no ride spell of its own).
UPDATE `npc_spellclick_spells` SET `spell_id` = 61424  WHERE `npc_entry` IN (32633, 32640);
UPDATE `npc_spellclick_spells` SET `spell_id` = 122729 WHERE `npc_entry` = 62809;
UPDATE `npc_spellclick_spells` SET `spell_id` = 46598  WHERE `npc_entry` = 305;

-- 2) the passengers' "on update - enter the summoner's vehicle" rows go: the installer's board is the only one
--    (a second board on a seated accessory aborts and unsummons it).
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `id` = 10 AND `entryorguid` IN (32638, 32639, 32641, 32642, 62821, 62822);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `id` = 0  AND `entryorguid` IN (231085, 231086);

-- 3) the Brutosaur's passengers ran SmartAI only for that board row and have no other rows now.
--    The yak's passengers (62821/62822) keep SmartAI: they carry other smart_scripts rows (id 10000).
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` IN (231085, 231086) AND `AIName` = 'SmartAI';
--
-- Kept from 2026_09_26_03: creature_template 305 VehicleId 8702, its vehicle_template_accessory rows (minion = 1),
-- the passengers' npcflag (auctioneer / mailbox) and the vehicle_seat_addon rows for seats 24814/24815.
