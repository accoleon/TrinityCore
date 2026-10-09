-- ============================================================================
-- Trading Post (Perks) + Delves world data
--
-- Ported from third-party-cores/stefalwow (DoomcoreCustom fork), sql/custom/world:
--   Systems/TradingPost/TradingPostTables.sql
--   Systems/TradingPost/TradingPostNPCs.sql
--   Delves/9999_99_99_99_delves.sql
--   Delves/_toReview.sql
--   Delves/AtalAman/AtalAman_setup.sql
--   Delves/TheShadowEnclave/TheShadowEnclave_setup.sql
--
-- AtalAman/AtalAman_spawns.sql (~69 KB) is deliberately NOT ported (a spawn pack
-- that tools/tdb-port can derive from the mine); see docs/evidence/tp360/EVIDENCE.md.
--
-- Adaptations (all listed in docs/evidence/tp360/EVIDENCE.md):
--   * perks_monthly_rotation gained a DELETE guard (source inserted with an
--     AUTO_INCREMENT PK and was not idempotent).
--   * the Spiritpaw Cage (GO 579108) gameobject_template_addon row is inserted
--     only when the GO template exists; 579108 is absent from this core's TDB.
-- The delve/perks ScriptNames reference C++ that this core does not ship (the
-- DoomcoreCustom scripts); the SQL is ported verbatim and the scripts are listed
-- in the evidence file.
-- ============================================================================

-- ============================================================================
-- WORLD DATABASE TABLES - Perks and Delves
-- ============================================================================

-- Perks Program: Vendor items
CREATE TABLE IF NOT EXISTS `perks_vendor_items` (
  `VendorItemID` INT NOT NULL COMMENT 'Unique vendor item ID in the perks system',
  `MountID` INT NOT NULL DEFAULT '0' COMMENT 'Mount ID (0 if not a mount)',
  `BattlePetSpeciesID` INT NOT NULL DEFAULT '0' COMMENT 'Battle pet species ID (0 if N/A)',
  `TransmogSetID` INT NOT NULL DEFAULT '0' COMMENT 'Transmog set ID (0 if N/A)',
  `ItemModifiedAppearanceID` INT NOT NULL DEFAULT '0' COMMENT 'Item modified appearance ID (0 if N/A)',
  `TransmogIllusionID` INT NOT NULL DEFAULT '0' COMMENT 'Transmog illusion ID (0 if N/A)',
  `ToyID` INT NOT NULL DEFAULT '0' COMMENT 'Toy ID (0 if N/A)',
  `WarbandSceneID` INT NOT NULL DEFAULT '0' COMMENT 'Warband scene ID (0 if N/A)',
  `Price` INT NOT NULL DEFAULT '0' COMMENT 'Cost in Traders Tender',
  `OriginalPrice` INT NOT NULL DEFAULT '0' COMMENT 'Pre-discount price (0 = no discount)',
  `AvailableUntil` INT UNSIGNED NOT NULL DEFAULT '0' COMMENT 'Unix timestamp expiry',
  `Disabled` TINYINT UNSIGNED NOT NULL DEFAULT '0' COMMENT '1 = item disabled',
  `DoesNotExpire` TINYINT UNSIGNED NOT NULL DEFAULT '0' COMMENT '1 = permanent item',
  PRIMARY KEY (`VendorItemID`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program vendor item definitions';

DELETE FROM `perks_vendor_items` WHERE `VendorItemID` IN (947, 1000, 1306, 1316, 1322, 1331, 1354, 1361);
INSERT INTO `perks_vendor_items` (`VendorItemID`, `MountID`, `BattlePetSpeciesID`, `TransmogSetID`, `ItemModifiedAppearanceID`, `TransmogIllusionID`, `ToyID`, `WarbandSceneID`, `Price`, `OriginalPrice`, `AvailableUntil`, `Disabled`, `DoesNotExpire`) VALUES 
(947, 0, 0, 0, 249023, 0, 0, 0, 200, 0, 1798642800, 0, 0),
(1000, 1218012, 0, 0, 0, 0, 0, 0, 700, 0, 1798642800, 0, 0),
(1306, 1270523, 0, 0, 0, 0, 0, 0, 500, 0, 1798642800, 0, 0),
(1316, 0, 0, 0, 302232, 0, 0, 0, 100, 0, 1798642800, 0, 0),
(1322, 0, 0, 0, 304086, 0, 0, 0, 80, 0, 1798642800, 0, 0),
(1331, 0, 0, 5355, 0, 0, 0, 0, 150, 0, 1798642800, 0, 0),
(1354, 0, 0, 0, 304226, 0, 0, 0, 80, 0, 1798642800, 0, 0),
(1361, 0, 0, 0, 304091, 0, 0, 0, 80, 0, 1798642800, 0, 0);

-- Perks Program: Monthly rotation
CREATE TABLE IF NOT EXISTS `perks_monthly_rotation` (
  `rotation_id` INT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT 'Primary key',
  `month_start` INT UNSIGNED NOT NULL COMMENT 'Unix timestamp: rotation start',
  `month_end` INT UNSIGNED NOT NULL COMMENT 'Unix timestamp: rotation end',
  `vendor_item_id` INT NOT NULL COMMENT 'FK to perks_vendor_items.VendorItemID',
  `comment` VARCHAR(255) DEFAULT NULL COMMENT 'Human-readable label (e.g. March 2026)',
  PRIMARY KEY (`rotation_id`),
  KEY `idx_rotation_dates` (`month_start`, `month_end`),
  KEY `idx_vendor_item` (`vendor_item_id`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program monthly item rotation schedule';

DELETE FROM `perks_monthly_rotation` WHERE `month_start` = 1772377200 AND `month_end` = 1798642800;
INSERT INTO `perks_monthly_rotation` (`month_start`, `month_end`, `vendor_item_id`, `comment`) VALUES
(1772377200, 1798642800, 1316, 'March 2026 - Transmog Appearance'),
(1772377200, 1798642800, 1000, 'March 2026 - Mount'),
(1772377200, 1798642800, 1322, 'March 2026 - Transmog Set'),
(1772377200, 1798642800, 947,  'March 2026 - Unknown Item 947'),
(1772377200, 1798642800, 1331, 'March 2026 - Unknown Item 1331'),
(1772377200, 1798642800, 1306, 'March 2026 - Mount (Freezable)');

-- Perks Program: Activity intervals
CREATE TABLE IF NOT EXISTS `perks_activity_intervals` (
  `interval_id`  INT UNSIGNED NOT NULL COMMENT 'IntervalID from PerksActivityXInterval.db2',
  `month_start`  INT UNSIGNED NOT NULL COMMENT 'Unix timestamp: window open (0 = always)',
  `month_end`    INT UNSIGNED NOT NULL COMMENT 'Unix timestamp: window close (INT_MAX = always)',
  `is_threshold` TINYINT UNSIGNED NOT NULL DEFAULT 0
                 COMMENT '0 = main activity list, 1 = trailing milestone slots',
  `comment`      VARCHAR(255) DEFAULT NULL,
  PRIMARY KEY (`interval_id`, `month_start`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program activity interval schedule';

INSERT INTO `perks_activity_intervals` (`interval_id`, `month_start`, `month_end`, `is_threshold`, `comment`) VALUES
(4,   0, 2147483647, 0, 'Permanent interval 4'),
(5,   0, 2147483647, 0, 'Permanent interval 5'),
(8,   0, 2147483647, 0, 'Permanent interval 8'),
(37,  0, 2147483647, 0, 'Permanent interval 37'),
(110, 0, 2147483647, 0, 'Permanent interval 110'),
(111, 1740787200, 1743465600, 1, 'March 2026 threshold milestones (IntervalID 111)'),
(112, 1740787200, 1743465600, 1, 'March 2026 threshold milestones (IntervalID 112)'),
(113, 1740787200, 1743465600, 1, 'March 2026 threshold milestones (IntervalID 113)')
ON DUPLICATE KEY UPDATE `month_end` = VALUES(`month_end`), `comment` = VALUES(`comment`);

-- Perks Program: Current activities
CREATE TABLE IF NOT EXISTS `perks_current_activities` (
  `activity_id`  INT NOT NULL COMMENT 'PerksActivity ID from PerksActivity.db2',
  `is_threshold` TINYINT UNSIGNED NOT NULL DEFAULT '0'
                 COMMENT '0 = main list, 1 = threshold milestone slot',
  `month_start`  INT UNSIGNED NOT NULL COMMENT 'Unix timestamp: window open',
  `month_end`    INT UNSIGNED NOT NULL COMMENT 'Unix timestamp: window close',
  PRIMARY KEY (`activity_id`)
) ENGINE=INNODB DEFAULT CHARSET=utf8mb4 COMMENT='Perks Program direct activity list per Trading Post month';

INSERT INTO `perks_current_activities` (`activity_id`, `is_threshold`, `month_start`, `month_end`) VALUES
(6,   0, 1772377200, 1775055600), (10,  0, 1772377200, 1775055600), (11,  0, 1772377200, 1775055600),
(12,  0, 1772377200, 1775055600), (13,  0, 1772377200, 1775055600), (14,  0, 1772377200, 1775055600),
(61,  0, 1772377200, 1775055600), (65,  0, 1772377200, 1775055600), (66,  0, 1772377200, 1775055600),
(67,  0, 1772377200, 1775055600), (69,  0, 1772377200, 1775055600), (70,  0, 1772377200, 1775055600),
(73,  0, 1772377200, 1775055600), (266, 0, 1772377200, 1775055600), (267, 0, 1772377200, 1775055600),
(268, 0, 1772377200, 1775055600), (269, 0, 1772377200, 1775055600), (270, 0, 1772377200, 1775055600),
(271, 0, 1772377200, 1775055600), (312, 0, 1772377200, 1775055600), (313, 0, 1772377200, 1775055600),
(323, 0, 1772377200, 1775055600), (380, 0, 1772377200, 1775055600), (415, 0, 1772377200, 1775055600),
(416, 0, 1772377200, 1775055600), (417, 0, 1772377200, 1775055600), (418, 0, 1772377200, 1775055600),
(419, 0, 1772377200, 1775055600), (420, 0, 1772377200, 1775055600), (421, 0, 1772377200, 1775055600),
(422, 0, 1772377200, 1775055600), (423, 0, 1772377200, 1775055600), (435, 0, 1772377200, 1775055600),
(441, 0, 1772377200, 1775055600), (446, 0, 1772377200, 1775055600), (478, 0, 1772377200, 1775055600),
(479, 0, 1772377200, 1775055600), (501, 0, 1772377200, 1775055600), (502, 0, 1772377200, 1775055600),
(503, 0, 1772377200, 1775055600), (540, 0, 1772377200, 1775055600), (541, 0, 1772377200, 1775055600),
(542, 0, 1772377200, 1775055600), (543, 0, 1772377200, 1775055600), (588, 0, 1772377200, 1775055600),
(606, 0, 1772377200, 1775055600), (607, 0, 1772377200, 1775055600), (608, 0, 1772377200, 1775055600),
(609, 0, 1772377200, 1775055600), (645, 0, 1772377200, 1775055600), (646, 0, 1772377200, 1775055600),
(670, 0, 1772377200, 1775055600), (683, 0, 1772377200, 1775055600), (684, 0, 1772377200, 1775055600),
(782, 0, 1772377200, 1775055600), (806, 0, 1772377200, 1775055600), (809, 0, 1772377200, 1775055600),
(852, 0, 1772377200, 1775055600), (889, 0, 1772377200, 1775055600), (890, 0, 1772377200, 1775055600),
(891, 0, 1772377200, 1775055600), (892, 0, 1772377200, 1775055600), (893, 0, 1772377200, 1775055600),
(905, 0, 1772377200, 1775055600), (913, 0, 1772377200, 1775055600), (914, 0, 1772377200, 1775055600),
(917, 0, 1772377200, 1775055600), (920, 0, 1772377200, 1775055600), (921, 0, 1772377200, 1775055600),
(922, 1, 1772377200, 1775055600), (924, 1, 1772377200, 1775055600), (927, 1, 1772377200, 1775055600),
(928, 1, 1772377200, 1775055600), (934, 1, 1772377200, 1775055600)
ON DUPLICATE KEY UPDATE `month_start` = VALUES(`month_start`), `month_end` = VALUES(`month_end`);
-- ==================== TradingPostNPCs.sql ====================
-- Trading Post (Perks)

-- NPC: 219243 Teha (Dornogal)
-- NPC: 219244 Andee Seabraid (Dornogal)
-- NPC: 249042 Zalani
-- NPC: 185473 Zen'kala
-- NPC: 185472 Shiri

-- Quest: 66858 Tour the Trading Post

INSERT IGNORE INTO `creature_questender` VALUES
(185468, 66858, 0);

-- cleanup
UPDATE `creature_template` SET `ScriptName` = '' WHERE `ScriptName` = 'npc_perks_program_vendor';

-- ==================== Delves/9999_99_99_99_delves.sql ====================
-- 2) Re-apply the full Midnight/Journeys state bundle
DELETE FROM `world_state`
WHERE `ID` IN (17742, 18233, 18448, 21379, 22847, 29511, 29512, 29609, 30924, 31021, 31023, 31024, 31025);

INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `AreaIDs`, `ScriptName`, `Comment`) VALUES
(17742, 2, NULL, NULL, '', 'Season sub-index - sniff: 2'),
(18233, 1, NULL, NULL, '', 'Season lock state for Midnight-era client snapshots (66709).'),
(18448, 1, NULL, NULL, '', 'Expansion season index - sniff: 1 (Midnight).'),
(21379, 39, NULL, NULL, '', 'Traveler''s Log tab gate: AdventureJournal PC 104831 -> WSExpr 38537 -> WS[21379] > 1. Retail value: 39.'),
(22847, 1, NULL, NULL, '', 'Delves Season 1 Journey unlock gate: Covenant.db2 ID 36 RequiredPlayerConditionID=150464 -> ModifierTree 428532 -> PlayersRealmWorldState(22847)==1'),
(29511, 5, NULL, NULL, '', 'Current Mythic+ season index for Midnight S1 gates.'),
(29512, 4, NULL, NULL, '', 'Current DelvesSeasonID for Midnight S1 gates.'),
(29609, 4, NULL, NULL, '', 'Delves season display state for Midnight S1.'),
(30924, 5, NULL, NULL, '', 'Midnight Journeys gate phase switch; used by WSExpr 51500/51502.'),
(31021, 20, NULL, NULL, '', 'Renown max quantity worldstate: The Amani Tribe.'),
(31023, 20, NULL, NULL, '', 'Renown max quantity worldstate: The Hara''ti.'),
(31024, 20, NULL, NULL, '', 'Renown max quantity worldstate: Silvermoon Court.'),
(31025, 20, NULL, NULL, '', 'Renown max quantity worldstate: The Singularity.');

-- ==================== Delves/_toReview.sql ====================


-- Instance Templates
INSERT INTO instance_template (map, parent, script) VALUES 
(2962, 0, 'instance_atal_aman_delve'),
(2952, 0, 'instance_shadow_enclave_delve')
ON DUPLICATE KEY UPDATE script=VALUES(script);

-- Scenarios (map + difficulty → scenario ID)
DELETE FROM scenarios WHERE (map = 2962 AND difficulty = 208) OR (map = 2952 AND difficulty = 208);
INSERT INTO scenarios (map, difficulty, scenario_A, scenario_H) VALUES 
(2962, 208, 3147, 3147),
(2952, 208, 3154, 3154);

-- Creature Templates (ScriptNames, Flags, VehicleIds, etc.)
-- Delve Handler
UPDATE creature_template SET ScriptName = 'npc_enter_delve', npcflag = npcflag | 1 WHERE entry = 212407;
-- Perks Vendor
UPDATE creature_template SET ScriptName = 'npc_perks_program_vendor', npcflag = npcflag | 1 WHERE entry = 249042;
-- Atal'Aman Delve
UPDATE creature_template SET ScriptName = 'npc_fleek' WHERE entry = 252930;
UPDATE creature_template SET ScriptName = 'npc_hexbound_ritualist' WHERE entry = 253321;
UPDATE creature_template SET ScriptName = 'npc_consumption_of_nalorakk' WHERE entry = 247106;
UPDATE creature_template SET ScriptName = 'npc_spiritflayer_jinma' WHERE entry = 258372;
UPDATE creature_template SET ScriptName = 'npc_leave_o_bot', npcflag = 16777216, VehicleId = 8163 WHERE entry = 205496;
-- Shadow Enclave Delve
UPDATE creature_template SET ScriptName = 'npc_lord_antenorian' WHERE entry = 246717;
UPDATE creature_template SET ScriptName = 'npc_darkcaller' WHERE entry IN (250242, 251899, 251898);
UPDATE creature_template SET ScriptName = 'npc_void_focus_se' WHERE entry = 250266;
UPDATE creature_template SET ScriptName = 'npc_valeera_companion', npcflag = npcflag | 1 WHERE entry = 248567;

-- Content Tuning (Delve scaling)
UPDATE creature_template_difficulty SET ContentTuningID = 4898 WHERE entry IN (
    258372, 252930, 253321, 247106, 252948, -- Atal'Aman
    246717, 250242, 251899, 251898, 250266, 250275, 246352, 246348, 246357, 257834 -- Shadow Enclave
);

-- GameObject Templates
-- Collector's Cache
UPDATE gameobject_template SET ScriptName = 'go_perks_collectors_cache' WHERE entry = 565101;
-- Leave Delve portal
UPDATE gameobject_template SET ScriptName = 'go_leave_delve' WHERE entry = 408227;
-- Spiritpaw Cage (Atal'Aman)
UPDATE gameobject_template SET `type` = 10, `IconName` = 'questinteract', `castBarCaption` = 'Unlocking', `Data0` = 4210, `Data3` = 2147483647, `Data10` = 1257535, `Data22` = 24815, `Data27` = 1, `Data30` = 1, ScriptName = 'go_spiritpaw_cage' WHERE entry = 579108;

-- Creature Text
DELETE FROM creature_text WHERE CreatureID IN (258372, 247106, 252948, 246831, 246717);
INSERT INTO creature_text (CreatureID, GroupID, ID, TEXT, TYPE, LANGUAGE, Probability, Emote, Duration, Sound, BroadcastTextId, TextRange, COMMENT) VALUES
(258372, 0, 0, 'Show your face, $p. I make you pay for meddling!', 14, 0, 100, 0, 0, 0, 0, 0, 'Spiritflayer Jin''Ma - Spawn Yell'),
(247106, 0, 0, 'You disrupt de ritual, now you be de new sacrifice!', 14, 0, 100, 0, 0, 0, 0, 0, 'Consumption of Nalorakk - Aggro Yell'),
(252948, 0, 0, 'Me....run!', 12, 0, 100, 0, 0, 221108, 302833, 0, 'Spiritpaw Cubs - Freed 1'),
(252948, 0, 1, 'Rrrr... free!', 12, 0, 100, 0, 0, 221109, 302834, 0, 'Spiritpaw Cubs - Freed 2'),
(252948, 0, 2, 'Friend...yes!', 12, 0, 100, 0, 0, 221107, 302832, 0, 'Spiritpaw Cubs - Freed 3'),
(246831, 0, 0, 'De ritual must be completed!', 14, 0, 100, 0, 0, 0, 0, 0, 'Necrohex Soulbinder - Ritual Interrupted'),
(246717, 0, 0, 'The shadows... will consume... everything...', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Antenorian - Death Yell');

-- Gossip Menu Addon (LfgDungeonsID drives UI)
DELETE FROM gossip_menu_addon WHERE MenuID IN (39751, 40277);
INSERT INTO gossip_menu_addon (MenuID, FriendshipFactionID, LfgDungeonsID) VALUES 
(39751, 0, 3025), -- Atal'Aman
(40277, 0, 3069); -- Shadow Enclave

-- NPC SpellClick Spells
DELETE FROM npc_spellclick_spells WHERE npc_entry = 205496;
INSERT INTO npc_spellclick_spells (npc_entry, spell_id, cast_flags, user_type) VALUES (205496, 411497, 0, 0);

-- Creature Template Addon (Visuals/Anim)
DELETE FROM creature_template_addon WHERE entry = 205496;
INSERT INTO creature_template_addon (entry, PathId, mount, StandState, AnimTier, VisFlags, SheathState, PvpFlags, emote, aiAnimKit, movementAnimKit, meleeAnimKit, visibilityDistanceType, auras) VALUES
(205496, 0, 0, 0, 3, 0, 1, 0, 0, 0, 0, 0, 0, '');

-- GameObject Template Addon
DELETE FROM gameobject_template_addon WHERE entry = 579108;
INSERT INTO gameobject_template_addon (entry, faction, flags, WorldEffectID, AIAnimKitID)
SELECT 579108, 0, 0x40000, 0, 0 FROM DUAL WHERE EXISTS (SELECT 1 FROM gameobject_template WHERE entry = 579108);

-- Spell Script Names
DELETE FROM `spell_script_names` WHERE `ScriptName` = 'spell_delve_entry';
-- INSERT INTO spell_script_names (spell_id, ScriptName) VALUES (1260942, 'spell_delve_entry')
-- ON DUPLICATE KEY UPDATE ScriptName=VALUES(ScriptName);








-- ==================== Delves/AtalAman/AtalAman_setup.sql ====================
-- ============================================================
-- Atal'Aman Delve - Database Setup
-- ============================================================

-- instance_template: Register Map 2962 with our InstanceScript
INSERT INTO instance_template (map, parent, script)
VALUES (2962, 0, 'instance_atal_aman_delve')
ON DUPLICATE KEY UPDATE script = 'instance_atal_aman_delve';

-- creature_template: Assign ScriptName to the Enter Delve NPC
UPDATE creature_template SET ScriptName = 'npc_enter_delve' WHERE entry = 212407;

-- gameobject_template: Assign ScriptName to the Leave Delve portal
UPDATE gameobject_template SET ScriptName = 'go_leave_delve' WHERE entry = 408227;

-- spell_script_names: Register the Delve entry teleport spell
-- INSERT INTO spell_script_names (spell_id, ScriptName)
-- VALUES (1260942, 'spell_delve_entry')
-- ON DUPLICATE KEY UPDATE ScriptName = 'spell_delve_entry';

-- gossip_menu_addon: LfgDungeonsID drives the tier-selection UI (from 12.0.1 sniff)
DELETE FROM gossip_menu_addon WHERE MenuID = 39751;
INSERT INTO gossip_menu_addon (MenuID, FriendshipFactionID, LfgDungeonsID) VALUES (39751, 0, 3025);

-- Shadow Enclave gossip_menu_addon
DELETE FROM gossip_menu_addon WHERE MenuID = 40277;
INSERT INTO gossip_menu_addon (MenuID, FriendshipFactionID, LfgDungeonsID) VALUES (40277, 0, 3069);

-- Delve Entry NPC Gossip
DELETE FROM `gossip_menu` WHERE `MenuID` IN (39751);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES ('39751', '16777378', '66527');
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (212407);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES ('212407', '39751', '66527');

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (39751);
INSERT INTO `gossip_menu_option` VALUES
('39751', '134444', '0', '0', 'Tier 1', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260938', NULL, '66527'),
('39751', '134443', '1', '0', 'Tier 2', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260942', NULL, '66527'),
('39751', '134442', '2', '0', 'Tier 3', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260946', NULL, '66527'),
('39751', '134441', '3', '0', 'Tier 4', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260950', NULL, '66527'),
('39751', '134440', '4', '0', 'Tier 5', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260954', NULL, '66527'),
('39751', '134439', '5', '0', 'Tier 6', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260957', NULL, '66527'),
('39751', '134438', '6', '0', 'Tier 7', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260960', NULL, '66527'),
('39751', '134437', '7', '0', 'Tier 8', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260963', NULL, '66527'),
('39751', '134436', '8', '0', 'Tier 9', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260967', NULL, '66527'),
('39751', '134435', '9', '0', 'Tier 10', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260970', NULL, '66527'),
('39751', '134434', '10', '0', 'Tier 11', '0', '0', '0', '0', '0', NULL, '0', '0', NULL, '0', '1260973', NULL, '66527');

DELETE FROM `npc_text` WHERE `id` IN (16777378);
INSERT INTO `npc_text` VALUES
('16777378', '1', '0', '0', '0', '0', '0', '0', '0', '292789', '0', '0', '0', '0', '0', '0', '0', '66527');


-- ============================================================
-- Shared Delve Objects (all delves)
-- ============================================================

-- Delve Campfire (GO 618844) — SpellCaster, spell 1272119 (heal + well-fed buff)
UPDATE gameobject_template SET ScriptName = 'go_delve_campfire' WHERE entry = 618844;

-- Delvers' Supplies (NPC 207283) — vendor/repair/companion
UPDATE creature_template SET ScriptName = 'npc_delvers_supplies' WHERE entry = 207283;

-- ==================== Delves/TheShadowEnclave/TheShadowEnclave_setup.sql ====================
-- ============================================================
-- Shadow Enclave Delve - Database Setup
-- Map 2952, Scenario 3154, Difficulty 208
-- ============================================================

-- Instance template for Shadow Enclave Delve
INSERT INTO instance_template (map, parent, script)
VALUES (2952, 0, 'instance_shadow_enclave_delve')
ON DUPLICATE KEY UPDATE script='instance_shadow_enclave_delve';

-- Scenario mapping (map + difficulty → scenario ID)
DELETE FROM scenarios WHERE map = 2952 AND difficulty = 208;
INSERT INTO scenarios (map, difficulty, scenario_A, scenario_H) VALUES (2952, 208, 3154, 3154);

-- Lord Antenorian (Final boss - Step 4)
UPDATE creature_template SET ScriptName = 'npc_lord_antenorian' WHERE entry = 246717;

-- Darkcaller Lysaille (Ritual - Step 2)
UPDATE creature_template SET ScriptName = 'npc_darkcaller' WHERE entry = 250242;

-- Darkcaller Cimberon (Ritual - Step 2)
UPDATE creature_template SET ScriptName = 'npc_darkcaller' WHERE entry = 251899;

-- Darkcaller Thelamorn (Ritual - Step 2)
UPDATE creature_template SET ScriptName = 'npc_darkcaller' WHERE entry = 251898;

-- Void Focus (Step 1 - destroy to advance)
UPDATE creature_template SET ScriptName = 'npc_void_focus_se' WHERE entry = 250266;

-- Valeera Sanguinar (Companion NPC - trait config UI)
UPDATE creature_template SET ScriptName = 'npc_valeera_companion', npcflag = npcflag | 1 WHERE entry = 248567;

UPDATE creature_template_difficulty SET ContentTuningID = 4898 WHERE entry IN (
    246717,  -- Lord Antenorian
    250242,  -- Darkcaller Lysaille
    251899,  -- Darkcaller Cimberon
    251898,  -- Darkcaller Thelamorn
    250266,  -- Void Focus
    250275,  -- Antenorian's Devoted
    246352,  -- Bladesworn Cultist
    246348,  -- Shadowspawn
    246357,  -- Shadowburn Vortex
    257834   -- Eye of Antenorian
);

-- Gossip menu addon for Shadow Enclave — LfgDungeonsID drives the tier-selection UI
DELETE FROM gossip_menu_addon WHERE MenuID = 40277;
INSERT INTO gossip_menu_addon (MenuID, FriendshipFactionID, LfgDungeonsID) VALUES (40277, 0, 3069);

-- Lord Antenorian death yell
DELETE FROM creature_text WHERE CreatureID = 246717;
INSERT INTO creature_text (CreatureID, GroupID, ID, TEXT, TYPE, LANGUAGE, Probability, Emote, Duration, Sound, BroadcastTextId, TextRange, COMMENT) VALUES
(246717, 0, 0, 'The shadows... will consume... everything...', 14, 0, 100, 0, 0, 0, 0, 0, 'Lord Antenorian - Death Yell');