-- The Venomous Abyss (map 3004, JournalInstance 1320): the raid frame on Normal (difficulty 14; also 15, 16 and the
-- raid finder wings 17). Eight encounters in journal order, each boss creature on one melee AI that sets the
-- encounter state; boss loot from JournalEncounterItem. Boss abilities are not in this file.
-- The spawn pack (LoreWalker's sniff-like rows for the entries our DB knows, trash included) is the file
-- the_venomous_abyss_spawns. The outer entrance is the areatrigger 524012 (map 2916 (5823.2, -10400.4, -98.9),
-- LibRover data_dungeons.lua:872 'Vaults of Atal'Utek/0 47.25,20.51 -x- The Venomous Abyss') whose TELEPORT action
-- targets world_safe_locs 200074; both exist already.
-- Raid finder rows for Heroic 3311 (difficulty 15), Mythic 3312 (16) and Normal 3313 (14), at the entrance (world_safe_locs 200074).
-- Every boss creature runs boss_the_venomous_abyss and is hostile: the templates are DB2-only (faction 35, no sniff).
-- Bosses LoreWalker's sniff lacks (261835, 261848, 257911, 259854), at DungeonEncounter points of the journal:
-- * First Mate Nama 261835: JournalEncounter 2894 (The Lost Explorers) MapX/MapY 0.49254, 0.31869 on UiMap 2609
-- -> UiMapAssignment 69570 (x 175..940, y -113.75..1033.75): x = 940 - 0.31869*765 = 696.2, y = 1033.75 - 0.49254*1147.5 = 468.6.
-- z = the floor of Scrollsage Iku's sniffed spawn 16 yd south (696.44, 452.7, 451.684).
-- * Trader Gebbo 261848: the council's third member, 6 yd east of Iku (the encounter's sniffed member), same floor.
-- * Zul'jan 257911: JournalEncounter 2883 (The Coiled Altar) 0.50085, 0.77249 on UiMap 2610 -> UiMapAssignment 69578
-- (x 980..1755, y -581.25..581.25): x = 1755 - 0.77249*775 = 1156.3, y = 581.25 - 0.50085*1162.5 = -1.0.
-- * Hex Lord Malacrass 259854: his encounter partner's point, 6 yd north of Zul'jan.
-- (the conversion reproduces the sniffed Entombed Sentinels at 0.5200, 0.2754 on UiMap 2608: (714, -356) vs Breath of Ula'tek (724, -356).)
-- the floor at (1156.3, -1.0): bots position reads vmap ground 447.49 there (x 1120..1156 alike)
-- The Instance Portal (gameobject 253127) of LoreWalker's sniff, at the sniffed position; Dock 377254 and 588904 are left out.
-- Loot: the JournalEncounterItem rows of each encounter (DifficultyMask -1) on one creature of the encounter, through the
-- difficulty 0 row every difficulty falls back to. The gear and tokens (Flags 0) are one equal-chance group (one piece
-- per kill); the Flags 4 rows (recipes, decor) drop on their own at an assumed 5% (no measured rate). Flags 2, 6 and 8
-- rows (mount, trophies, two weapons, Hex Lord's Gaze) are left out: their source rules are not in the journal data.

DELETE FROM `creature` WHERE `guid` IN (99401975, 99401976, 99401977, 99401978);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99401975, 261835, 3004, '14,15,16,17', 696.2, 468.6, 451.684, 4.712, 604800),
(99401976, 261848, 3004, '14,15,16,17', 702.4, 452.7, 451.684, 3.14159, 604800),
(99401977, 257911, 3004, '14,15,16,17', 1156.3, -1, 447.5, 3.14159, 604800),
(99401978, 259854, 3004, '14,15,16,17', 1156.3, 5, 447.5, 3.14159, 604800);

DELETE FROM `creature_loot_template` WHERE `Entry` IN (257368, 258558, 261843);
DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`, `Item`) IN ((257347, 244343), (257347, 268201), (257347, 268206), (257347, 268233), (257347, 268234), (257347, 268252), (257347, 268257), (257347, 270163), (257347, 270174), (257347, 270918), (257347, 270919), (257347, 270920), (257911, 268211), (257911, 268222), (257911, 268225), (257911, 268231), (257911, 268237), (257911, 268243), (257911, 268253), (257911, 268255), (257911, 268256), (257911, 268259), (257911, 270169), (257911, 270173), (257911, 275937), (257911, 279131), (259181, 268205), (259181, 268214), (259181, 268246), (259181, 268249), (259181, 268254), (259181, 268260), (259181, 270161), (259181, 270166), (259181, 270926), (259181, 270927), (259181, 270928), (259181, 272361), (259927, 268203), (259927, 268208), (259927, 268216), (259927, 268218), (259927, 268229), (259927, 268230), (259927, 268235), (259927, 268236), (259927, 268240), (259927, 268245), (259927, 268248), (259927, 270930), (259927, 279115), (259927, 280305), (259927, 281227), (268956, 268202), (268956, 268207), (268956, 268215), (268956, 268265), (268956, 270168), (268956, 270175), (268956, 271874), (268956, 271875), (268956, 271876), (268956, 271878), (268956, 279129), (268956, 279500));
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `GroupId`, `Comment`) VALUES
(257347, 0, 244343, 5, 0, 'Sszorak - Vessel of the Howling Ossuary (JournalEncounterItem Flags 4, assumed 5%)'),
(257347, 0, 268201, 0, 1, 'Sszorak - Venomous Boneglaive'),
(257347, 0, 268206, 0, 1, 'Sszorak - Slithering Savage\'s Gavel'),
(257347, 0, 268233, 0, 1, 'Sszorak - Ferocious Scaleboots'),
(257347, 0, 268234, 0, 1, 'Sszorak - Ruthless Slaughtergrips'),
(257347, 0, 268252, 0, 1, 'Sszorak - Apex Brute\'s Claw Ring'),
(257347, 0, 268257, 0, 1, 'Sszorak - Caustic Chain-Wrapped Sash'),
(257347, 0, 270163, 0, 1, 'Sszorak - Sszorak\'s Ferocity'),
(257347, 0, 270174, 0, 1, 'Sszorak - Idol of the Howling Nexus'),
(257347, 0, 270918, 0, 1, 'Sszorak - Venomwoven Relic'),
(257347, 0, 270919, 0, 1, 'Sszorak - Venomcured Relic'),
(257347, 0, 270920, 0, 1, 'Sszorak - Venomcast Relic'),
(257368, 0, 268220, 0, 1, 'The Twin Fangs - Scaleplate Strangulators'),
(257368, 0, 268223, 0, 1, 'The Twin Fangs - Ophidian Fangmail'),
(257368, 0, 268241, 0, 1, 'The Twin Fangs - Ornaments of the Eternal Coil'),
(257368, 0, 268251, 0, 1, 'The Twin Fangs - Amulet of the Twin Fangs'),
(257368, 0, 268261, 0, 1, 'The Twin Fangs - Bespittled Slitherslippers'),
(257368, 0, 268264, 0, 1, 'The Twin Fangs - Ravenous Feaster\'s Fang'),
(257368, 0, 270170, 0, 1, 'The Twin Fangs - Vexhul\'s Everflowing Gland'),
(257368, 0, 270171, 0, 1, 'The Twin Fangs - Preternatural Antivenom'),
(257368, 0, 270914, 0, 1, 'The Twin Fangs - Venomwoven Effigy'),
(257368, 0, 270915, 0, 1, 'The Twin Fangs - Venomcured Effigy'),
(257368, 0, 270916, 0, 1, 'The Twin Fangs - Venomcast Effigy'),
(257368, 0, 273070, 5, 0, 'The Twin Fangs - Pattern: Adorned Fang (JournalEncounterItem Flags 4, assumed 5%)'),
(257368, 0, 279122, 5, 0, 'The Twin Fangs - Venom-Fanged Font (JournalEncounterItem Flags 4, assumed 5%)'),
(257911, 0, 268211, 0, 1, 'The Coiled Altar - Baleful Hexblade'),
(257911, 0, 268222, 0, 1, 'The Coiled Altar - Reckless Spirit Breastplate'),
(257911, 0, 268225, 0, 1, 'The Coiled Altar - Coiled Hex Legguards'),
(257911, 0, 268231, 0, 1, 'The Coiled Altar - Soulslither Spaulders'),
(257911, 0, 268237, 0, 1, 'The Coiled Altar - Cuisses of the Uncoiled Union'),
(257911, 0, 268243, 0, 1, 'The Coiled Altar - Grasps of the Eternal Shadow'),
(257911, 0, 268253, 0, 1, 'The Coiled Altar - Silken Voodoo Drape'),
(257911, 0, 268255, 0, 1, 'The Coiled Altar - Cackling Soultreads'),
(257911, 0, 268256, 0, 1, 'The Coiled Altar - Sash of the Forlorn Vessel'),
(257911, 0, 268259, 0, 1, 'The Coiled Altar - Girdle of Toxic Regret'),
(257911, 0, 270169, 0, 1, 'The Coiled Altar - Hex Lord\'s Dooming Idol'),
(257911, 0, 270173, 0, 1, 'The Coiled Altar - Zul\'jin\'s Guillotine Technique'),
(257911, 0, 275937, 5, 0, 'The Coiled Altar - Hex Lord\'s Visage (JournalEncounterItem Flags 4, assumed 5%)'),
(257911, 0, 279131, 5, 0, 'The Coiled Altar - Pillar of the Coiled Isle (JournalEncounterItem Flags 4, assumed 5%)'),
(258558, 0, 264716, 5, 0, 'Entombed Sentinels - Hexed Tomb Brazier (JournalEncounterItem Flags 4, assumed 5%)'),
(258558, 0, 268197, 0, 1, 'Entombed Sentinels - Spine of the Hissing Abyss'),
(258558, 0, 268198, 0, 1, 'Entombed Sentinels - Caustic Keeper-Crusher'),
(258558, 0, 268204, 0, 1, 'Entombed Sentinels - Ancient Construct\'s Venomshiv'),
(258558, 0, 268219, 0, 1, 'Entombed Sentinels - Shadow Hunter\'s Warmask'),
(258558, 0, 268224, 0, 1, 'Entombed Sentinels - Venom Warden\'s Greaves'),
(258558, 0, 268228, 0, 1, 'Entombed Sentinels - Venom-Singed Cuffs'),
(258558, 0, 268250, 0, 1, 'Entombed Sentinels - Sentinel\'s Vitriolic Chain'),
(258558, 0, 270165, 0, 1, 'Entombed Sentinels - Keeper\'s Seething Core'),
(258558, 0, 270910, 0, 1, 'Entombed Sentinels - Venomwoven Idol'),
(258558, 0, 270911, 0, 1, 'Entombed Sentinels - Venomcured Idol'),
(258558, 0, 270912, 0, 1, 'Entombed Sentinels - Venomcast Idol'),
(259181, 0, 268205, 0, 1, 'Vashnik the Malignant - Venomancer\'s Winged Channeler'),
(259181, 0, 268214, 0, 1, 'Vashnik the Malignant - Malignant Toothed Edge'),
(259181, 0, 268246, 0, 1, 'Vashnik the Malignant - Frothing Venom Spaulders'),
(259181, 0, 268249, 0, 1, 'Vashnik the Malignant - Vile Alchemist\'s Band'),
(259181, 0, 268254, 0, 1, 'Vashnik the Malignant - Serpentine Mixing Belt'),
(259181, 0, 268260, 0, 1, 'Vashnik the Malignant - Scaled Fiend\'s Warboots'),
(259181, 0, 270161, 0, 1, 'Vashnik the Malignant - Fang of Umbral Malignance'),
(259181, 0, 270166, 0, 1, 'Vashnik the Malignant - Vashnik\'s Sanguine Rancor'),
(259181, 0, 270926, 0, 1, 'Vashnik the Malignant - Venomwoven Icon'),
(259181, 0, 270927, 0, 1, 'Vashnik the Malignant - Venomcured Icon'),
(259181, 0, 270928, 0, 1, 'Vashnik the Malignant - Venomcast Icon'),
(259181, 0, 272361, 5, 0, 'Vashnik the Malignant - Venomous Pyre (JournalEncounterItem Flags 4, assumed 5%)'),
(259927, 0, 268203, 0, 1, 'Nek\'zali the Soulcoiler - Hexing Spiritrender'),
(259927, 0, 268208, 0, 1, 'Nek\'zali the Soulcoiler - Strongblood\'s Ceremonial Cleaver'),
(259927, 0, 268216, 0, 1, 'Nek\'zali the Soulcoiler - Cursed Reliquary Cincture'),
(259927, 0, 268218, 0, 1, 'Nek\'zali the Soulcoiler - Nek\'zali\'s Spiritwalkers'),
(259927, 0, 268229, 0, 1, 'Nek\'zali the Soulcoiler - Skullguard of the Risen Sacrifice'),
(259927, 0, 268230, 0, 1, 'Nek\'zali the Soulcoiler - Crown of the Eternal Fang'),
(259927, 0, 268235, 0, 1, 'Nek\'zali the Soulcoiler - Vestment of the Awakening'),
(259927, 0, 268236, 0, 1, 'Nek\'zali the Soulcoiler - Initiate\'s Sacrificial Tights'),
(259927, 0, 268240, 0, 1, 'Nek\'zali the Soulcoiler - Restless Spirit Shackles'),
(259927, 0, 268245, 0, 1, 'Nek\'zali the Soulcoiler - Entombed Cultist\'s Sabatons'),
(259927, 0, 268248, 0, 1, 'Nek\'zali the Soulcoiler - Amani Summoning Shawl'),
(259927, 0, 270930, 0, 1, 'Nek\'zali the Soulcoiler - Tomb-Creeper\'s Claw'),
(259927, 0, 279115, 5, 0, 'Nek\'zali the Soulcoiler - Soulcoiler\'s Ritual Candle (JournalEncounterItem Flags 4, assumed 5%)'),
(259927, 0, 280305, 5, 0, 'Nek\'zali the Soulcoiler - Soulcoil Remnant (JournalEncounterItem Flags 4, assumed 5%)'),
(259927, 0, 281227, 5, 0, 'Nek\'zali the Soulcoiler - Soulcoiler\'s Rush\'kah (JournalEncounterItem Flags 4, assumed 5%)'),
(261843, 0, 268196, 0, 1, 'The Lost Explorers - Venom-Slashed Scuteward'),
(261843, 0, 268200, 0, 1, 'The Lost Explorers - Gebbo\'s Backup Blaster'),
(261843, 0, 268210, 0, 1, 'The Lost Explorers - Malevolent Spiritcudgel'),
(261843, 0, 268227, 0, 1, 'The Lost Explorers - Unpossessed Skullsash'),
(261843, 0, 268239, 0, 1, 'The Lost Explorers - Shellbound Bracers'),
(261843, 0, 268242, 0, 1, 'The Lost Explorers - Errant Scrollsage\'s Hood'),
(261843, 0, 268258, 0, 1, 'The Lost Explorers - Boots of the Reckless Wayfarer'),
(261843, 0, 270160, 0, 1, 'The Lost Explorers - First Mate\'s Shellward'),
(261843, 0, 270164, 0, 1, 'The Lost Explorers - Gebbo\'s Bottomless Bag'),
(261843, 0, 270922, 0, 1, 'The Lost Explorers - Venomwoven Remnant'),
(261843, 0, 270923, 0, 1, 'The Lost Explorers - Venomcured Remnant'),
(261843, 0, 270924, 0, 1, 'The Lost Explorers - Venomcast Remnant'),
(261843, 0, 279118, 5, 0, 'The Lost Explorers - Lost Explorers\' Mailbox (JournalEncounterItem Flags 4, assumed 5%)'),
(268956, 0, 268202, 0, 1, 'Ula\'tek - Jaw of the Shackled Goddess'),
(268956, 0, 268207, 0, 1, 'Ula\'tek - Caustic Repose Greatbow'),
(268956, 0, 268215, 0, 1, 'Ula\'tek - Abyssal Broodfiend\'s Bardiche'),
(268956, 0, 268265, 0, 1, 'Ula\'tek - Aqirbane Reliquary'),
(268956, 0, 270168, 0, 1, 'Ula\'tek - Font of Venomous Rage'),
(268956, 0, 270175, 0, 1, 'Ula\'tek - Voracious Heart of Ula\'tek'),
(268956, 0, 271874, 0, 1, 'Ula\'tek - Venomkeeper\'s Horrific Cowl'),
(268956, 0, 271875, 0, 1, 'Ula\'tek - Gaze of the Coiled Watcher'),
(268956, 0, 271876, 0, 1, 'Ula\'tek - Awoken Dreadfang Cuirass'),
(268956, 0, 271878, 0, 1, 'Ula\'tek - Chausses of Unbound Rancor'),
(268956, 0, 279129, 0, 1, 'Ula\'tek - The Venomous Abyss Gleaming Trophy'),
(268956, 0, 279500, 5, 0, 'Ula\'tek - "Rage of the Shackled" Mural (JournalEncounterItem Flags 4, assumed 5%)');

UPDATE `creature_template_difficulty` SET `LootID`=257347 WHERE `Entry`=257347 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=258558 WHERE `Entry`=258558 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=259927 WHERE `Entry`=259927 AND `DifficultyID`=0;
UPDATE `creature_template_difficulty` SET `LootID`=261843 WHERE `Entry`=261843 AND `DifficultyID`=0;

DELETE FROM `gameobject` WHERE `guid`=99401601;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99401601, 253127, 3004, '14,15,16,17', -80.54, 0.0338716, 562.261, 3.15399, 0.999981, -0.0062002, 300, 255, 1);

DELETE FROM `instance_template` WHERE `map`=3004;
INSERT INTO `instance_template` (`map`, `parent`, `script`) VALUES
(3004, 0, 'instance_the_venomous_abyss');

DELETE FROM `lfg_dungeon_template` WHERE `dungeonId` IN (3311, 3312, 3313);
INSERT INTO `lfg_dungeon_template` (`dungeonId`, `name`, `position_x`, `position_z`) VALUES
(3311, 'The Venomous Abyss', -45, 557.83),
(3312, 'The Venomous Abyss', -45, 557.83),
(3313, 'The Venomous Abyss', -45, 557.83);
