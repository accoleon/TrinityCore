-- Den of Nalorakk (map 2825, JournalInstance 1311) as a dungeon: instance script, the three bosses' scripts, the
-- Sentinel of Winter spawn the sniff (build 66838) lacks, and the bosses' loot from JournalEncounterItem.
-- Boss entries: Mythic Dungeon Tools' DenOfNalorakk.lua marks 241812, 244100 and 246404 isBoss; 241812 and 246404 are
-- the sniff's spawns (faction 16, ContentTuning 3906), 244100 is DBM's Sentinel of Winter creature.
-- 244100 has no sniffed template data (faction 35, friendly): the hostile faction of the sniffed Hoardmonger and Nalorakk.
-- Sentinel of Winter at JournalEncounter 2777's map point (UiMap 2514: 0.42867, 0.23663 -> UiMapAssignment 69195's
-- region), floor Z read at that point in a map 2825 instance (`bots position`: surface 52.18, navmesh poly 0.1 yd away).
-- Loot: JournalEncounterItem rows of encounters 2776-2778 (DifficultyMask -1). The gear is one equal-chance group (one
-- piece per kill); the Flags 4 rows (a recipe and a decor item) drop on their own at an assumed 5% (no measured rate).
-- 271681 (JournalEncounterItem 47147, WorldStateExpression 52104) is a seasonal row and is left out.

DELETE FROM `creature` WHERE `guid`=12190000;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(12190000, 244100, 2825, 16368, 16390, '1,2,8,23,205', 4587.1, -5213.5, 52.18, 3.14159, 7200);

DELETE FROM `creature_loot_template` WHERE `Entry`=246404;
DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`, `Item`) IN ((241812, 250248), (241812, 251143), (241812, 251144), (241812, 251145), (241812, 251146), (241812, 251147), (241812, 251148), (244100, 250244), (244100, 251149), (244100, 251150), (244100, 251151), (244100, 251152), (244100, 251153), (244100, 251154), (244100, 251155));
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `GroupId`, `Comment`) VALUES
(241812, 0, 250248, 0, 1, 'The Hoardmonger - Mycolic Medicine (Trinket)'),
(241812, 0, 251143, 0, 1, 'The Hoardmonger - Grim Harvest Gloves (Hands)'),
(241812, 0, 251144, 0, 1, 'The Hoardmonger - Autumn\'s Boon Belt (Waist)'),
(241812, 0, 251145, 0, 1, 'The Hoardmonger - Forgotten Tribe Footguards (Feet)'),
(241812, 0, 251146, 0, 1, 'The Hoardmonger - Scavenger\'s Spaulders (Shoulder)'),
(241812, 0, 251147, 0, 1, 'The Hoardmonger - Hoarded Harvest Wrap (Chest)'),
(241812, 0, 251148, 0, 1, 'The Hoardmonger - Pilfered Precious Band (Finger)'),
(244100, 0, 250244, 0, 1, 'Sentinel of Winter - Permafrost Essence (Trinket)'),
(244100, 0, 251149, 0, 1, 'Sentinel of Winter - Victor\'s Flashfrozen Blade (Two-Hand)'),
(244100, 0, 251150, 0, 1, 'Sentinel of Winter - Tempest\'s Shelter (Shield)'),
(244100, 0, 251151, 0, 1, 'Sentinel of Winter - Sentinel Challenger\'s Prize (Chest)'),
(244100, 0, 251152, 0, 1, 'Sentinel of Winter - Season\'s Turn Gauntlets (Hands)'),
(244100, 0, 251153, 0, 1, 'Sentinel of Winter - Arctic Explorer\'s Legwraps (Feet)'),
(244100, 0, 251154, 0, 1, 'Sentinel of Winter - Winter\'s Embrace Bracers (Wrist)'),
(244100, 0, 251155, 0, 1, 'Sentinel of Winter - Tribal Defender\'s Cord (Waist)'),
(246404, 0, 250229, 0, 1, 'Nalorakk - Idol of the War Loa (Trinket)'),
(246404, 0, 251156, 0, 1, 'Nalorakk - Fallen Speaker\'s Staff (Two-Hand)'),
(246404, 0, 251158, 0, 1, 'Nalorakk - Nalorakk\'s Nightmare (Head)'),
(246404, 0, 251159, 0, 1, 'Nalorakk - War Trial Vestments (Chest)'),
(246404, 0, 251160, 0, 1, 'Nalorakk - Forest Dream Leg-guards (Legs)'),
(246404, 0, 251173, 0, 1, 'Nalorakk - Yoke of the Charging Bear (Neck)'),
(246404, 0, 251214, 0, 1, 'Nalorakk - Bonds of the Hash\'ura (Hands)'),
(246404, 0, 256737, 5, 0, 'Nalorakk - Formula: Enchant Chest - Mark of Nalorakk (JournalEncounterItem Flags 4, assumed 5%)'),
(246404, 0, 264332, 5, 0, 'Nalorakk - Amani Ritual Altar (JournalEncounterItem Flags 4, assumed 5%)');

DELETE FROM `instance_template` WHERE `map`=2825;
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(2825, 0, 'instance_den_of_nalorakk');
