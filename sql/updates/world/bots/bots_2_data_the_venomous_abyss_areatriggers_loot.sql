-- The Venomous Abyss (map 3004): areatrigger_create_properties for the spells of the raid (SPELL_EFFECT_CREATE_AREATRIGGER 179 reads the row
-- as (EffectMiscValue, IsCustom 0); SPELL_AURA_AREA_TRIGGER 395 the same). There is no sniff: every shape, size and effect below is derived
-- from the DB2 (spell effect radius, spell description, the damage or aura spell the trigger applies) and is a proposal, not a measured value.
-- The duration of an areatrigger is the duration of the creating spell or aura; a spell without one (-1) gets an areatrigger that
-- at_venomous_abyss_ground removes when the encounter stops. Template action: ActionType 0 casts the spell on a unit that enters (removed on
-- leaving), TargetType 2 = enemies of the caster, 0 = any unit. Part B (creature_loot_template) follows at the end.
-- Corrosive Spit 1291478 (2 s) / 1293292 (0.5 s): line 6 yd wide (the 3 yd either side of the bearing the Spawn of Vexhul script used), 60 yd long
-- Vile Flood 1294293 (aura on Vexhul, 14 s): a 60 degree cone, 45 yd long: the arc and range the Vile Flood script used for the torrent
-- Coiling Ichor 1290814 (aura on a player, 12 s): 8 yd: no radius in the DB2; shrinking over time not modelled
-- Coiling Ichor 1292619 (aura on a player, 12 s): same as 42488
-- Submerge 1308556 effect 1 (no duration): 6 yd: the impact radius of the same spell (effect 0 radius 6.0); the Noxious Slick lasts until the encounter ends
-- Bounce 1299855 (no duration; the mushroom despawns 17 s after it lands): 3 yd: no radius in the DB2, a mushroom cap; the mushroom is faction 35, so the action targets any unit
-- Axegrinder 1283841 (aura on the Axegrinder add, 60 s): 4 yd: the radius of the impacts of Axegrinder 1283840 (effects 0 and 1 radius 4.0)
-- Soulcoil Well 1284032 (no duration): 8 yd: no radius in the DB2; the well deals 1290390 every second to the players inside
-- Soulcoil Well 1285620 (aura on the well, no duration): same as 41698
-- Latent Cultist 1287198 (5 s): 6 yd: the radius of the spirit burst 1292899 (effect 0 radius 6.0)
-- Latent Cultist 1289985 (aura): same as 42081
-- Latent Cultist 1287060: same as 42081
-- Latent Cultist 1289180: same as 42081
-- Latent Cultist 1289182: same as 42081
-- Latent Cultist 1289183: same as 42081
-- Latent Cultist 1289184: same as 42081
-- Congealed Gore 1292505 (120 s) / Submerge 1303133: 4 yd: no radius in the DB2
-- Congealed Gore 1306922 (6 s): 4 yd: no radius in the DB2
-- Caustic Residue 1296602 / 1306721: 4 yd: no radius in the DB2
-- Aftershock 1310501 / 1313690 (30 s): 6 yd: radius of Mighty Thud 1296133 ("within $1296133a1 yds")
-- Tainted Blood 1310099 (8 s): 5 yd: effect 0 base points of 1310099 ("within $s1 yards")
-- Mutagenic Venom 1310498 (aura on a player, 5 s): 8 yd: radius of the damage 1309759 (effect 0 radius 8.0)
-- Hungering Pyre 1306666 (aura, 7.5 s): 10 yd: radius of the pyre damage 1289855 (effect 0 radius 10.0)
-- Frostfire Volley 1295893 (60 s): 10 yd: radius of the volley impact (effect 1 radius 10.0)
-- Frostfire Volley 1295985: same as 43010
-- Part B: the Journal items of The Coiled Altar (JournalEncounter 2883, loot on Zul'jan 257911) and Ula'tek (2895, 268956) with JournalEncounterItem Flags 2, 6 and 8.
-- JournalEncounterItem Flags: 8 = a named weapon of the final bosses (Wowhead lists it on Normal, Heroic, Mythic like the Flags 0 gear): it joins the
-- equal-chance gear group 1; Flags 2 (the mount and the trophies) and Flags 6 (2 and 4) = collectibles at a 1% chance (the mount is guaranteed only on Mythic).

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (41840, 41880, 42053, 42081, 42263, 42265, 42266, 42267, 42488, 42654, 42733, 42841, 43010, 43023, 43094, 43347, 43934, 43963, 44108, 44250, 44301, 44310);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(41840, 0, 41840, 0, 0, 4, 4, 'at_venomous_abyss_ground'),
(41880, 0, 41880, 0, 0, 8, 8, 'at_venomous_abyss_ground'),
(42053, 0, 42053, 0, 0, 6, 6, ''),
(42081, 0, 42081, 0, 0, 6, 6, 'at_venomous_abyss_ground'),
(42263, 0, 42263, 0, 0, 6, 6, ''),
(42265, 0, 42265, 0, 0, 6, 6, ''),
(42266, 0, 42266, 0, 0, 6, 6, ''),
(42267, 0, 42267, 0, 0, 6, 6, ''),
(42488, 0, 42488, 0, 0, 8, 8, 'at_venomous_abyss_ground'),
(42654, 0, 42654, 0, 0, 8, 8, 'at_venomous_abyss_ground'),
(42733, 0, 42733, 0, 3, 8, 8, 'at_venomous_abyss_ground'),
(42841, 0, 42841, 0, 3, 8, 8, 'at_venomous_abyss_ground'),
(43010, 0, 43010, 0, 0, 10, 10, ''),
(43023, 0, 43023, 0, 0, 10, 10, ''),
(43094, 0, 43094, 0, 0, 4, 4, ''),
(43347, 0, 43347, 0, 0, 3, 3, 'at_venomous_abyss_ground'),
(43934, 0, 43934, 0, 0, 10, 10, ''),
(43963, 0, 43963, 0, 0, 4, 4, ''),
(44108, 0, 44108, 0, 0, 6, 6, 'at_venomous_abyss_ground'),
(44250, 0, 44250, 0, 0, 5, 5, ''),
(44301, 0, 44301, 0, 0, 6, 6, ''),
(44310, 0, 44310, 0, 0, 8, 8, '');

DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `AreaTriggerCreatePropertiesId`=42733;
INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `Idx`, `VerticeX`, `VerticeY`) VALUES
(42733, 0, 0, 0, -3),
(42733, 0, 1, 60, -3),
(42733, 0, 2, 60, 3),
(42733, 0, 3, 0, 3);

DELETE FROM `areatrigger_template` WHERE `Id` IN (41698, 41840, 41880, 42053, 42081, 42263, 42265, 42266, 42267, 42390, 42488, 42634, 42654, 42733, 42841, 43010, 43023, 43094, 43347, 43934, 43963, 44108, 44250, 44301, 44310);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(41698, 0),
(41840, 0),
(41880, 0),
(42053, 0),
(42081, 0),
(42263, 0),
(42265, 0),
(42266, 0),
(42267, 0),
(42390, 0),
(42488, 0),
(42634, 0),
(42654, 0),
(42733, 0),
(42841, 0),
(43010, 0),
(43023, 0),
(43094, 0),
(43347, 0),
(43934, 0),
(43963, 0),
(44108, 0),
(44250, 0),
(44301, 0),
(44310, 0);

DELETE FROM `areatrigger_template_actions` WHERE `AreaTriggerId` IN (41840, 42053, 42081, 42263, 42265, 42266, 42267, 42390, 42634, 42733, 42841, 43094, 43347, 43963, 44108, 44250, 44301);
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`, `IsCustom`, `ActionType`, `ActionParam`, `TargetType`) VALUES
(41840, 0, 0, 1285017, 2),
(42053, 0, 0, 1288554, 2),
(42081, 0, 0, 1288554, 2),
(42263, 0, 0, 1288554, 2),
(42265, 0, 0, 1288554, 2),
(42266, 0, 0, 1288554, 2),
(42267, 0, 0, 1288554, 2),
(42390, 0, 0, 1288554, 2),
(42634, 0, 0, 1292552, 2),
(42733, 0, 0, 1293295, 2),
(42841, 0, 0, 1294605, 2),
(43094, 0, 0, 1296667, 2),
(43347, 0, 0, 1299854, 0),
(43963, 0, 0, 1292552, 2),
(44108, 0, 0, 1309471, 2),
(44250, 0, 0, 1310102, 2),
(44301, 0, 0, 1310500, 2);

DELETE FROM `creature_loot_template` WHERE `ItemType`=0 AND (`Entry`, `Item`) IN ((257911, 268209), (257911, 268213), (257911, 275938), (268956, 271092), (268956, 271093), (268956, 275658), (268956, 279125), (268956, 279127));
INSERT INTO `creature_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `GroupId`, `Comment`) VALUES
(257911, 0, 268209, 0, 1, 'The Coiled Altar - Aman\'muso, Warlord\'s Vengeance'),
(257911, 0, 268213, 0, 1, 'The Coiled Altar - Maze-roa, Warlord\'s Fury'),
(257911, 0, 275938, 1, 0, 'The Coiled Altar - Hex Lord\'s Gaze'),
(268956, 0, 271092, 0, 1, 'Ula\'tek - Jan\'thrazet, the Soul Fang'),
(268956, 0, 271093, 0, 1, 'Ula\'tek - Zatha\'tek, Breath of Corruption'),
(268956, 0, 275658, 1, 0, 'Ula\'tek - Primeval Skyfriend'),
(268956, 0, 279125, 1, 0, 'Ula\'tek - The Venomous Abyss Aureate Trophy'),
(268956, 0, 279127, 1, 0, 'Ula\'tek - The Venomous Abyss Argent Trophy');
