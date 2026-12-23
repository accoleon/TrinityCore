-- Quest items of spawned chests that gameobject_questitem names and no loot row gives: one quest-only row under the
-- chest's own loot id (chestPersonalLoot, or chestLoot where it has one).
DELETE FROM `gameobject_loot_template` WHERE (`Entry`, `ItemType`, `Item`) IN (
    (1853, 0, 59145), (9819, 0, 49207), (9820, 0, 49207), (9676, 0, 49207), (28398, 0, 52483), (49566, 0, 102491),
    (56754, 0, 118617), (56755, 0, 118618), (56756, 0, 118619), (65904, 0, 136791), (65905, 0, 136792), (65906, 0, 136793),
    (66866, 0, 138394), (71309, 0, 143836), (79218, 0, 155856), (110417, 0, 191138), (110902, 0, 191659),
    (120965, 0, 211863), (417136, 0, 223896), (417138, 0, 223896), (136462, 0, 256685));
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(1853, 0, 59145, 100, 1, 1, 0, 1, 1, 'Bloodsail Orders'),
(9819, 0, 49207, 100, 1, 1, 0, 1, 1, 'Azsharite Formation'),
(9820, 0, 49207, 100, 1, 1, 0, 1, 1, 'Azsharite Formation'),
(9676, 0, 49207, 100, 1, 1, 0, 1, 1, 'Azsharite Formation'),
(28398, 0, 52483, 100, 1, 1, 0, 1, 1, 'Kaja''Cola Zero-One'),
(49566, 0, 102491, 100, 1, 1, 0, 1, 1, 'Lunar Rock'),
(56754, 0, 118617, 100, 1, 1, 0, 1, 1, 'Horribly Acidic Solution'),
(56755, 0, 118618, 100, 1, 1, 0, 1, 1, 'Strange Brass Compass'),
(56756, 0, 118619, 100, 1, 1, 0, 1, 1, 'Soulsever Blade'),
(65904, 0, 136791, 100, 1, 1, 0, 1, 1, 'The Master''s Journal pt. 1'),
(65905, 0, 136792, 100, 1, 1, 0, 1, 1, 'The Master''s Journal pt. 2'),
(65906, 0, 136793, 100, 1, 1, 0, 1, 1, 'The Master''s Journal pt. 3'),
(66866, 0, 138394, 100, 1, 1, 0, 1, 1, 'Suramar Leyline Map'),
(71309, 0, 143836, 100, 1, 1, 0, 1, 1, 'Tri-Disc of Fire'),
(79218, 0, 155856, 100, 1, 1, 0, 1, 1, 'Weathered Supply Crate'),
(110417, 0, 191138, 100, 1, 1, 0, 1, 1, 'Clinging Gustbloom'),
(110902, 0, 191659, 100, 1, 1, 0, 1, 1, 'Cindershard Coal'),
(120965, 0, 211863, 100, 1, 1, 0, 1, 1, 'Sizzling Magma Core'),
(417136, 0, 223896, 100, 1, 1, 0, 1, 1, 'Intriguing Scrap'),
(417138, 0, 223896, 100, 1, 1, 0, 1, 1, 'Intriguing Scrap'),
(136462, 0, 256685, 100, 1, 1, 0, 1, 1, 'Fallen Hunter');

-- Fallen Hunter (quest 93094, six of item 256685): the six points of the RestedXP guide, on the navmesh.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99549000 AND 99549005;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99549000, 588832, 0, 0, 0, '0', 0, 0, 0, -1, 6208.09, -6109.18, 370.655, 0, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0),
(99549001, 588832, 0, 0, 0, '0', 0, 0, 0, -1, 6209.88, -6184.36, 349.006, 0, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0),
(99549002, 588832, 0, 0, 0, '0', 0, 0, 0, -1, 6126.94, -6234.48, 344.313, 0, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0),
(99549003, 588832, 0, 0, 0, '0', 0, 0, 0, -1, 6016.56, -6194.21, 352.8, 0, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0),
(99549004, 588832, 0, 0, 0, '0', 0, 0, 0, -1, 6094.12, -6156.62, 360.172, 0, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0),
(99549005, 588832, 0, 0, 0, '0', 0, 0, 0, -1, 6138.87, -6040.27, 385.675, 0, 0, 0, 0, 1, 60, 255, 1, '', NULL, 0);

-- "Scrapped Golems" (28226): a dying War Reaver leaves each of the four piles of parts one time in five; a pile offers two parts and gives
-- the one picked.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` IN (206971, 206972, 206973, 206974);
DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 7039 AND `id` BETWEEN 10 AND 13)
    OR (`source_type` = 1 AND `entryorguid` IN (206971, 206972, 206973, 206974));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(7039, 0, 10, 0, 6, 0, 20, 0, 0, 50, 206971, 120, 1, 'War Reaver - On Death - Summon War Reaver Parts'),
(7039, 0, 11, 0, 6, 0, 20, 0, 0, 50, 206972, 120, 1, 'War Reaver - On Death - Summon War Reaver Parts'),
(7039, 0, 12, 0, 6, 0, 20, 0, 0, 50, 206973, 120, 1, 'War Reaver - On Death - Summon War Reaver Parts'),
(7039, 0, 13, 0, 6, 0, 20, 0, 0, 50, 206974, 120, 1, 'War Reaver - On Death - Summon War Reaver Parts'),
(206971, 1, 0, 1, 62, 0, 100, 12382, 0, 56, 63336, 1, 7, 'War Reaver Parts - On Gossip Option 0 Selected - Add Item'),
(206971, 1, 1, 2, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206971, 1, 2, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206971, 1, 3, 4, 62, 0, 100, 12382, 1, 56, 63333, 1, 7, 'War Reaver Parts - On Gossip Option 1 Selected - Add Item'),
(206971, 1, 4, 5, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206971, 1, 5, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206972, 1, 0, 1, 62, 0, 100, 12383, 0, 56, 63336, 1, 7, 'War Reaver Parts - On Gossip Option 0 Selected - Add Item'),
(206972, 1, 1, 2, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206972, 1, 2, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206972, 1, 3, 4, 62, 0, 100, 12383, 1, 56, 63335, 1, 7, 'War Reaver Parts - On Gossip Option 1 Selected - Add Item'),
(206972, 1, 4, 5, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206972, 1, 5, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206973, 1, 0, 1, 62, 0, 100, 12384, 0, 56, 63336, 1, 7, 'War Reaver Parts - On Gossip Option 0 Selected - Add Item'),
(206973, 1, 1, 2, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206973, 1, 2, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206973, 1, 3, 4, 62, 0, 100, 12384, 1, 56, 63334, 1, 7, 'War Reaver Parts - On Gossip Option 1 Selected - Add Item'),
(206973, 1, 4, 5, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206973, 1, 5, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206974, 1, 0, 1, 62, 0, 100, 12385, 0, 56, 63333, 1, 7, 'War Reaver Parts - On Gossip Option 0 Selected - Add Item'),
(206974, 1, 1, 2, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206974, 1, 2, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn'),
(206974, 1, 3, 4, 62, 0, 100, 12385, 1, 56, 63335, 1, 7, 'War Reaver Parts - On Gossip Option 1 Selected - Add Item'),
(206974, 1, 4, 5, 61, 0, 100, 0, 0, 72, 0, 0, 7, 'War Reaver Parts - Link - Close Gossip'),
(206974, 1, 5, 0, 61, 0, 100, 0, 0, 41, 0, 0, 1, 'War Reaver Parts - Link - Despawn');
