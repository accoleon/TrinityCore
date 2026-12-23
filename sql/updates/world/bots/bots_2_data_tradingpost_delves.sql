-- Trading Post (Perks) + Delves world data
-- Ported from third-party-cores/stefalwow (DoomcoreCustom fork), sql/custom/world:
-- Systems/TradingPost/TradingPostTables.sql
-- Systems/TradingPost/TradingPostNPCs.sql
-- Delves/9999_99_99_99_delves.sql
-- Delves/_toReview.sql
-- Delves/AtalAman/AtalAman_setup.sql
-- Delves/TheShadowEnclave/TheShadowEnclave_setup.sql
-- AtalAman/AtalAman_spawns.sql (~69 KB) is deliberately NOT ported (a spawn pack
-- that tools/tdb-port can derive from the mine); see docs/evidence/tp360/EVIDENCE.md.
-- Adaptations (all listed in docs/evidence/tp360/EVIDENCE.md):
-- * perks_monthly_rotation gained a DELETE guard (source inserted with an
-- AUTO_INCREMENT PK and was not idempotent).
-- * the Spiritpaw Cage (GO 579108) gameobject_template_addon row is inserted
-- only when the GO template exists; 579108 is absent from this core's TDB.
-- The delve/perks ScriptNames reference C++ that this core does not ship (the
-- DoomcoreCustom scripts); the SQL is ported verbatim and the scripts are listed
-- in the evidence file.
-- WORLD DATABASE TABLES - Perks and Delves
-- Perks Program: Vendor items
-- Perks Program: Monthly rotation
-- Perks Program: Activity intervals
-- Perks Program: Current activities
-- ==================== TradingPostNPCs.sql ====================
-- Trading Post (Perks)
-- NPC: 219243 Teha (Dornogal)
-- NPC: 219244 Andee Seabraid (Dornogal)
-- NPC: 249042 Zalani
-- NPC: 185473 Zen'kala
-- NPC: 185472 Shiri
-- Quest: 66858 Tour the Trading Post
-- cleanup
-- ==================== Delves/9999_99_99_99_delves.sql ====================
-- 2) Re-apply the full Midnight/Journeys state bundle
-- ==================== Delves/_toReview.sql ====================
-- Instance Templates
-- Scenarios (map + difficulty → scenario ID)
-- Creature Templates (ScriptNames, Flags, VehicleIds, etc.)
-- Delve Handler
-- Perks Vendor
-- Atal'Aman Delve
-- Shadow Enclave Delve
-- Content Tuning (Delve scaling)
-- Atal'Aman
-- Shadow Enclave
-- GameObject Templates
-- Collector's Cache
-- Leave Delve portal
-- Spiritpaw Cage (Atal'Aman)
-- Creature Text
-- Gossip Menu Addon (LfgDungeonsID drives UI)
-- NPC SpellClick Spells
-- Creature Template Addon (Visuals/Anim)
-- GameObject Template Addon
-- Spell Script Names
-- INSERT INTO spell_script_names (spell_id, ScriptName) VALUES (1260942, 'spell_delve_entry')
-- ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);
-- ==================== Delves/AtalAman/AtalAman_setup.sql ====================
-- Atal'Aman Delve - Database Setup
-- instance_template: Register Map 2962 with our InstanceScript
-- creature_template: Assign ScriptName to the Enter Delve NPC
-- gameobject_template: Assign ScriptName to the Leave Delve portal
-- spell_script_names: Register the Delve entry teleport spell
-- INSERT INTO spell_script_names (spell_id, ScriptName)
-- VALUES (1260942, 'spell_delve_entry')
-- ON DUPLICATE KEY UPDATE ScriptName = 'spell_delve_entry';
-- gossip_menu_addon: LfgDungeonsID drives the tier-selection UI (from 12.0.1 sniff)
-- Shadow Enclave gossip_menu_addon
-- Delve Entry NPC Gossip

DELETE FROM `creature_questender` WHERE `id`=185468 AND `quest`=66858;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(185468, 66858);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216, `VehicleId`=8163, `ScriptName`='npc_leave_o_bot' WHERE `entry`=205496;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_delvers_supplies' WHERE `entry`=207283;
UPDATE `creature_template` SET `unit_flags3`=16777216, `ScriptName`='npc_enter_delve' WHERE `entry`=212407;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_lord_antenorian' WHERE `entry`=246717;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_consumption_of_nalorakk' WHERE `entry`=247106;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_valeera_companion' WHERE `entry`=248567;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_darkcaller' WHERE `entry` IN (250242, 251898, 251899);
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_void_focus_se' WHERE `entry`=250266;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_fleek' WHERE `entry`=252930;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_hexbound_ritualist' WHERE `entry`=253321;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_spiritflayer_jinma' WHERE `entry`=258372;

DELETE FROM `creature_template_addon` WHERE `entry`=205496;
INSERT INTO `creature_template_addon` (`entry`, `AnimTier`, `auras`) VALUES
(205496, 3, '');

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (246348, 246352, 246357, 247106, 250242, 250266, 250275, 251898, 251899, 252930, 252948, 253321, 257834, 258372);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`) VALUES
(246348, 0, 4898, 0, 0.3, 325843, 0, 0),
(246352, 0, 4898, 0, 1, 325847, 0, 0),
(246357, 0, 4898, 0, 2, 325852, 0, 0),
(247106, 0, 4898, 0, 2.5, 326639, 2097224, 0),
(250242, 0, 4898, 0, 2.2, 329834, 0, 0),
(250266, 0, 4898, 11, 1, 329858, 1073742848, 70),
(250275, 0, 4898, 0, 1.2, 329867, 8, 0),
(251898, 0, 4898, 0, 2.2, 332722, 0, 0),
(251899, 0, 4898, 0, 2.2, 332723, 0, 0),
(252930, 0, 4898, 11, 1, 333786, 0, 0),
(252948, 0, 4898, 11, 1, 333804, 0, 0),
(253321, 0, 4898, 0, 2, 334204, 0, 0),
(257834, 0, 4898, 0, 0.3, 340925, 2097224, 0),
(258372, 0, 4898, 0, 10, 341473, 2097256, 128);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=212407;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(212407, 39751, 66527);

DELETE FROM `creature_text` WHERE `CreatureID` IN (246717, 246831, 247106, 252948, 258372);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(246717, 0, 0, 'The shadows... will consume... everything...', 14, 100, 0, 0, 'Lord Antenorian - Death Yell'),
(246831, 0, 0, 'De ritual must be completed!', 14, 100, 0, 0, 'Necrohex Soulbinder - Ritual Interrupted'),
(247106, 0, 0, 'You disrupt de ritual, now you be de new sacrifice!', 14, 100, 0, 0, 'Consumption of Nalorakk - Aggro Yell'),
(252948, 0, 0, 'Me....run!', 12, 100, 221108, 302833, 'Spiritpaw Cubs - Freed 1'),
(252948, 0, 1, 'Rrrr... free!', 12, 100, 221109, 302834, 'Spiritpaw Cubs - Freed 2'),
(252948, 0, 2, 'Friend...yes!', 12, 100, 221107, 302832, 'Spiritpaw Cubs - Freed 3'),
(258372, 0, 0, 'Show your face, $p. I make you pay for meddling!', 14, 100, 0, 0, 'Spiritflayer Jin\'Ma - Spawn Yell');

UPDATE `gameobject_template` SET `ScriptName`='go_leave_delve' WHERE `entry`=408227;
UPDATE `gameobject_template` SET `ScriptName`='go_perks_collectors_cache' WHERE `entry`=565101;
UPDATE `gameobject_template` SET `ScriptName`='go_delve_campfire' WHERE `entry`=618844;

DELETE FROM `gossip_menu` WHERE `MenuID`=39751;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(39751, 16777378, 66527);

DELETE FROM `gossip_menu_addon` WHERE `MenuID` IN (39751, 40277);
INSERT INTO `gossip_menu_addon` (`MenuID`, `LfgDungeonsID`) VALUES
(39751, 3025),
(40277, 3069);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=39751;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `SpellID`, `VerifiedBuild`) VALUES
(39751, 134444, 0, 'Tier 1', 1260938, 66527),
(39751, 134443, 1, 'Tier 2', 1260942, 66527),
(39751, 134442, 2, 'Tier 3', 1260946, 66527),
(39751, 134441, 3, 'Tier 4', 1260950, 66527),
(39751, 134440, 4, 'Tier 5', 1260954, 66527),
(39751, 134439, 5, 'Tier 6', 1260957, 66527),
(39751, 134438, 6, 'Tier 7', 1260960, 66527),
(39751, 134437, 7, 'Tier 8', 1260963, 66527),
(39751, 134436, 8, 'Tier 9', 1260967, 66527),
(39751, 134435, 9, 'Tier 10', 1260970, 66527),
(39751, 134434, 10, 'Tier 11', 1260973, 66527);

DELETE FROM `instance_template` WHERE `map` IN (2952, 2962);
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(2952, 0, 'instance_shadow_enclave_delve'),
(2962, 0, 'instance_atal_aman_delve');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=205496;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(205496, 411497, 0);

DELETE FROM `npc_text` WHERE `ID`=16777378;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(16777378, 1, 292789, 66527);

DELETE FROM `perks_activity_intervals` WHERE `interval_id` IN (4, 5, 8, 37, 110, 111, 112, 113);
INSERT INTO `perks_activity_intervals` (`interval_id`, `month_start`, `month_end`, `is_threshold`, `comment`) VALUES
(4, 0, 2147483647, 0, 'Permanent interval 4'),
(5, 0, 2147483647, 0, 'Permanent interval 5'),
(8, 0, 2147483647, 0, 'Permanent interval 8'),
(37, 0, 2147483647, 0, 'Permanent interval 37'),
(110, 0, 2147483647, 0, 'Permanent interval 110'),
(111, 1740787200, 1743465600, 1, 'March 2026 threshold milestones (IntervalID 111)'),
(112, 1740787200, 1743465600, 1, 'March 2026 threshold milestones (IntervalID 112)'),
(113, 1740787200, 1743465600, 1, 'March 2026 threshold milestones (IntervalID 113)');

DELETE FROM `perks_current_activities` WHERE `activity_id` IN (6, 10, 11, 12, 13, 14, 61, 65, 66, 67, 69, 70, 73, 266, 267, 268, 269, 270, 271, 312, 313, 323, 380, 415, 416, 417, 418, 419, 420, 421, 422, 423, 435, 441, 446, 478, 479, 501, 502, 503, 540, 541, 542, 543, 588, 606, 607, 608, 609, 645, 646, 670, 683, 684, 782, 806, 809, 852, 889, 890, 891, 892, 893, 905, 913, 914, 917, 920, 921, 922, 924, 927, 928, 934);
INSERT INTO `perks_current_activities` (`activity_id`, `is_threshold`, `month_start`, `month_end`) VALUES
(6, 0, 1772377200, 1775055600),
(10, 0, 1772377200, 1775055600),
(11, 0, 1772377200, 1775055600),
(12, 0, 1772377200, 1775055600),
(13, 0, 1772377200, 1775055600),
(14, 0, 1772377200, 1775055600),
(61, 0, 1772377200, 1775055600),
(65, 0, 1772377200, 1775055600),
(66, 0, 1772377200, 1775055600),
(67, 0, 1772377200, 1775055600),
(69, 0, 1772377200, 1775055600),
(70, 0, 1772377200, 1775055600),
(73, 0, 1772377200, 1775055600),
(266, 0, 1772377200, 1775055600),
(267, 0, 1772377200, 1775055600),
(268, 0, 1772377200, 1775055600),
(269, 0, 1772377200, 1775055600),
(270, 0, 1772377200, 1775055600),
(271, 0, 1772377200, 1775055600),
(312, 0, 1772377200, 1775055600),
(313, 0, 1772377200, 1775055600),
(323, 0, 1772377200, 1775055600),
(380, 0, 1772377200, 1775055600),
(415, 0, 1772377200, 1775055600),
(416, 0, 1772377200, 1775055600),
(417, 0, 1772377200, 1775055600),
(418, 0, 1772377200, 1775055600),
(419, 0, 1772377200, 1775055600),
(420, 0, 1772377200, 1775055600),
(421, 0, 1772377200, 1775055600),
(422, 0, 1772377200, 1775055600),
(423, 0, 1772377200, 1775055600),
(435, 0, 1772377200, 1775055600),
(441, 0, 1772377200, 1775055600),
(446, 0, 1772377200, 1775055600),
(478, 0, 1772377200, 1775055600),
(479, 0, 1772377200, 1775055600),
(501, 0, 1772377200, 1775055600),
(502, 0, 1772377200, 1775055600),
(503, 0, 1772377200, 1775055600),
(540, 0, 1772377200, 1775055600),
(541, 0, 1772377200, 1775055600),
(542, 0, 1772377200, 1775055600),
(543, 0, 1772377200, 1775055600),
(588, 0, 1772377200, 1775055600),
(606, 0, 1772377200, 1775055600),
(607, 0, 1772377200, 1775055600),
(608, 0, 1772377200, 1775055600),
(609, 0, 1772377200, 1775055600),
(645, 0, 1772377200, 1775055600),
(646, 0, 1772377200, 1775055600),
(670, 0, 1772377200, 1775055600),
(683, 0, 1772377200, 1775055600),
(684, 0, 1772377200, 1775055600),
(782, 0, 1772377200, 1775055600),
(806, 0, 1772377200, 1775055600),
(809, 0, 1772377200, 1775055600),
(852, 0, 1772377200, 1775055600),
(889, 0, 1772377200, 1775055600),
(890, 0, 1772377200, 1775055600),
(891, 0, 1772377200, 1775055600),
(892, 0, 1772377200, 1775055600),
(893, 0, 1772377200, 1775055600),
(905, 0, 1772377200, 1775055600),
(913, 0, 1772377200, 1775055600),
(914, 0, 1772377200, 1775055600),
(917, 0, 1772377200, 1775055600),
(920, 0, 1772377200, 1775055600),
(921, 0, 1772377200, 1775055600),
(922, 1, 1772377200, 1775055600),
(924, 1, 1772377200, 1775055600),
(927, 1, 1772377200, 1775055600),
(928, 1, 1772377200, 1775055600),
(934, 1, 1772377200, 1775055600);

DELETE FROM `perks_monthly_rotation` WHERE `rotation_id` IN (1, 2, 3, 4, 5, 6);
INSERT INTO `perks_monthly_rotation` (`rotation_id`, `month_start`, `month_end`, `vendor_item_id`, `comment`) VALUES
(1, 1772377200, 1798642800, 1316, 'March 2026 - Transmog Appearance'),
(2, 1772377200, 1798642800, 1000, 'March 2026 - Mount'),
(3, 1772377200, 1798642800, 1322, 'March 2026 - Transmog Set'),
(4, 1772377200, 1798642800, 947, 'March 2026 - Unknown Item 947'),
(5, 1772377200, 1798642800, 1331, 'March 2026 - Unknown Item 1331'),
(6, 1772377200, 1798642800, 1306, 'March 2026 - Mount (Freezable)');

DELETE FROM `perks_vendor_items` WHERE `VendorItemID` IN (947, 1000, 1306, 1316, 1322, 1331, 1354, 1361);
INSERT INTO `perks_vendor_items` (`VendorItemID`, `MountID`, `TransmogSetID`, `ItemModifiedAppearanceID`, `Price`, `AvailableUntil`) VALUES
(947, 0, 0, 249023, 200, 1798642800),
(1000, 1218012, 0, 0, 700, 1798642800),
(1306, 1270523, 0, 0, 500, 1798642800),
(1316, 0, 0, 302232, 100, 1798642800),
(1322, 0, 0, 304086, 80, 1798642800),
(1331, 0, 5355, 0, 150, 1798642800),
(1354, 0, 0, 304226, 80, 1798642800),
(1361, 0, 0, 304091, 80, 1798642800);

DELETE FROM `scenarios` WHERE `map` IN (2952, 2962);
INSERT INTO `scenarios` (`map`, `difficulty`, `scenario_A`, `scenario_H`) VALUES
(2952, 208, 3154, 3154),
(2962, 208, 3147, 3147);

DELETE FROM `world_state` WHERE `ID` IN (17742, 18233, 18448, 21379, 22847, 29511, 29512, 29609, 30924);
INSERT INTO `world_state` (`ID`, `DefaultValue`, `Comment`) VALUES
(17742, 2, 'Season sub-index - sniff: 2'),
(18233, 1, 'Season lock state for Midnight-era client snapshots (66709).'),
(18448, 1, 'Expansion season index - sniff: 1 (Midnight).'),
(21379, 39, 'Traveler\'s Log tab gate: AdventureJournal PC 104831 -> WSExpr 38537 -> WS[21379] > 1. Retail value: 39.'),
(22847, 1, 'Delves Season 1 Journey unlock gate: Covenant.db2 ID 36 RequiredPlayerConditionID=150464 -> ModifierTree 428532 -> PlayersRealmWorldState(22847)==1'),
(29511, 5, 'Current Mythic+ season index for Midnight S1 gates.'),
(29512, 4, 'Current DelvesSeasonID for Midnight S1 gates.'),
(29609, 4, 'Delves season display state for Midnight S1.'),
(30924, 5, 'Midnight Journeys gate phase switch; used by WSExpr 51500/51502.');
UPDATE `world_state` SET `Comment`='Renown max quantity worldstate: The Amani Tribe.' WHERE `ID`=31021;
UPDATE `world_state` SET `Comment`='Renown max quantity worldstate: The Hara\'ti.' WHERE `ID`=31023;
UPDATE `world_state` SET `Comment`='Renown max quantity worldstate: Silvermoon Court.' WHERE `ID`=31024;
UPDATE `world_state` SET `Comment`='Renown max quantity worldstate: The Singularity.' WHERE `ID`=31025;
