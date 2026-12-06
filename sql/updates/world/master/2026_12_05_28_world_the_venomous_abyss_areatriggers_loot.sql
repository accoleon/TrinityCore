-- The Venomous Abyss (map 3004): areatrigger_create_properties for the spells of the raid (SPELL_EFFECT_CREATE_AREATRIGGER 179 reads the row
-- as (EffectMiscValue, IsCustom 0); SPELL_AURA_AREA_TRIGGER 395 the same). There is no sniff: every shape, size and effect below is derived
-- from the DB2 (spell effect radius, spell description, the damage or aura spell the trigger applies) and is a proposal, not a measured value.
-- The duration of an areatrigger is the duration of the creating spell or aura; a spell without one (-1) gets an areatrigger that
-- at_venomous_abyss_ground removes when the encounter stops. Template action: ActionType 0 casts the spell on a unit that enters (removed on
-- leaving), TargetType 2 = enemies of the caster, 0 = any unit. Part B (creature_loot_template) follows at the end.

DELETE FROM `areatrigger_template_actions` WHERE `IsCustom`=0 AND `AreaTriggerId` IN (42733,42841,42488,42654,44108,43347,41840,41698,41880,42081,42390,42053,42263,42265,42266,42267,42634,43963,43094,44301,44250,44310,43934,43010,43023,41459,41818,41870,42083,42396,41908,42183,42099,43492,41953,42089,44182,43381,43203,43204,43207,43664,43863,44109,44028,44328,37932,38420,45050);
DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `IsCustom`=0 AND `AreaTriggerCreatePropertiesId` IN (42733,42841,42488,42654,44108,43347,41840,41698,41880,42081,42390,42053,42263,42265,42266,42267,42634,43963,43094,44301,44250,44310,43934,43010,43023,41459,41818,41870,42083,42396,41908,42183,42099,43492,41953,42089,44182,43381,43203,43204,43207,43664,43863,44109,44028,44328,37932,38420,45050);
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id` IN (42733,42841,42488,42654,44108,43347,41840,41698,41880,42081,42390,42053,42263,42265,42266,42267,42634,43963,43094,44301,44250,44310,43934,43010,43023,41459,41818,41870,42083,42396,41908,42183,42099,43492,41953,42089,44182,43381,43203,43204,43207,43664,43863,44109,44028,44328,37932,38420,45050);
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id` IN (42733,42841,42488,42654,44108,43347,41840,41698,41880,42081,42390,42053,42263,42265,42266,42267,42634,43963,43094,44301,44250,44310,43934,43010,43023,41459,41818,41870,42083,42396,41908,42183,42099,43492,41953,42089,44182,43381,43203,43204,43207,43664,43863,44109,44028,44328,37932,38420,45050);
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`ActionSetId`,`ActionSetFlags`,`VerifiedBuild`) VALUES
(42733,0,0,0,0,0),
(42841,0,0,0,0,0),
(42488,0,0,0,0,0),
(42654,0,0,0,0,0),
(44108,0,0,0,0,0),
(43347,0,0,0,0,0),
(41840,0,0,0,0,0),
(41698,0,0,0,0,0),
(41880,0,0,0,0,0),
(42081,0,0,0,0,0),
(42390,0,0,0,0,0),
(42053,0,0,0,0,0),
(42263,0,0,0,0,0),
(42265,0,0,0,0,0),
(42266,0,0,0,0,0),
(42267,0,0,0,0,0),
(42634,0,0,0,0,0),
(43963,0,0,0,0,0),
(43094,0,0,0,0,0),
(44301,0,0,0,0,0),
(44250,0,0,0,0,0),
(44310,0,0,0,0,0),
(43934,0,0,0,0,0),
(43010,0,0,0,0,0),
(43023,0,0,0,0,0),
(41459,0,0,0,0,0),
(41818,0,0,0,0,0),
(41870,0,0,0,0,0),
(42083,0,0,0,0,0),
(42396,0,0,0,0,0),
(41908,0,0,0,0,0),
(42183,0,0,0,0,0),
(42099,0,0,0,0,0),
(43492,0,0,0,0,0),
(41953,0,0,0,0,0),
(42089,0,0,0,0,0),
(44182,0,0,0,0,0),
(43381,0,0,0,0,0),
(43203,0,0,0,0,0),
(43204,0,0,0,0,0),
(43207,0,0,0,0,0),
(43664,0,0,0,0,0),
(43863,0,0,0,0,0),
(44109,0,0,0,0,0),
(44028,0,0,0,0,0),
(44328,0,0,0,0,0),
(37932,0,0,0,0,0),
(38420,0,0,0,0,0),
(45050,0,0,0,0,0);

INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`MaxSummons`,`MaxUnits`,`PositionalSoundKitId`,`TimeToTargetScale`,`Speed`,`SpeedIsTime`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`Roll`,`Pitch`,`Yaw`,`TargetRoll`,`TargetPitch`,`TargetYaw`,`ScriptName`,`VerifiedBuild`) VALUES
(42733,0,42733,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,3,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Corrosive Spit 1291478 (2 s) / 1293292 (0.5 s): line 6 yd wide (the 3 yd either side of the bearing the Spawn of Vexhul script used), 60 yd long
(42841,0,42841,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,3,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Vile Flood 1294293 (aura on Vexhul, 14 s): torrent 10 yd wide, 45 yd long (the range the Vile Flood script used)
(42488,0,42488,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Coiling Ichor 1290814 (aura on a player, 12 s): 8 yd: no radius in the DB2; shrinking over time not modelled
(42654,0,42654,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Coiling Ichor 1292619 (aura on a player, 12 s): same as 42488
(44108,0,44108,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Submerge 1308556 effect 1 (no duration): 6 yd: the impact radius of the same spell (effect 0 radius 6.0); the Noxious Slick lasts until the encounter ends
(43347,0,43347,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,3,3,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Bounce 1299855 (no duration; the mushroom despawns 17 s after it lands): 3 yd: no radius in the DB2, a mushroom cap; the mushroom is faction 35, so the action targets any unit
(41840,0,41840,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,4,4,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Axegrinder 1283841 (aura on the Axegrinder add, 60 s): 4 yd: the radius of the impacts of Axegrinder 1283840 (effects 0 and 1 radius 4.0)
(41698,0,41698,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Soulcoil Well 1284032 (no duration): 8 yd: no radius in the DB2; the well deals 1290390 every second to the players inside
(41880,0,41880,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Soulcoil Well 1285620 (aura on the well, no duration): same as 41698
(42081,0,42081,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Latent Cultist 1287198 (5 s): 6 yd: the radius of the spirit burst 1292899 (effect 0 radius 6.0)
(42390,0,42390,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0), -- Latent Cultist 1289985 (aura): same as 42081
(42053,0,42053,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Latent Cultist 1287060: same as 42081
(42263,0,42263,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Latent Cultist 1289180: same as 42081
(42265,0,42265,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Latent Cultist 1289182: same as 42081
(42266,0,42266,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Latent Cultist 1289183: same as 42081
(42267,0,42267,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Latent Cultist 1289184: same as 42081
(42634,0,42634,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,4,4,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Congealed Gore 1292505 (120 s) / Submerge 1303133: 4 yd: no radius in the DB2
(43963,0,43963,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,4,4,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Congealed Gore 1306922 (6 s): 4 yd: no radius in the DB2
(43094,0,43094,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,4,4,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Caustic Residue 1296602 / 1306721: 4 yd: no radius in the DB2
(44301,0,44301,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Aftershock 1310501 / 1313690 (30 s): 6 yd: radius of Mighty Thud 1296133 ("within $1296133a1 yds")
(44250,0,44250,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Tainted Blood 1310099 (8 s): 5 yd: effect 0 base points of 1310099 ("within $s1 yards")
(44310,0,44310,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Mutagenic Venom 1310498 (aura on a player, 5 s): 8 yd: radius of the damage 1309759 (effect 0 radius 8.0)
(43934,0,43934,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,10,10,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Hungering Pyre 1306666 (aura, 7.5 s): 10 yd: radius of the pyre damage 1289855 (effect 0 radius 10.0)
(43010,0,43010,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,10,10,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Frostfire Volley 1295893 (60 s): 10 yd: radius of the volley impact (effect 1 radius 10.0)
(43023,0,43023,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,10,10,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Frostfire Volley 1295985: same as 43010
(41459,0,41459,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Coalesced Venom 1282403: no radius or effect source; 5 yd placeholder, no action
(41818,0,41818,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Helical Toxins 1284590: no radius or effect source; 5 yd placeholder, no action
(41870,0,41870,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Turbulent Gusts 1285447: no radius or effect source; 5 yd placeholder, no action
(42083,0,42083,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Viscous Cyst 1287008: no radius or effect source; 5 yd placeholder, no action
(42396,0,42396,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Caustic Globule 1289993 (10 s): no radius or effect source; 5 yd placeholder, no action
(41908,0,41908,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1285828 (30 s): no radius or effect source; 5 yd placeholder, no action
(42183,0,42183,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1285828 Normal row (30 s): no radius or effect source; 5 yd placeholder, no action
(42099,0,42099,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1287302 (25 s): no radius or effect source; 5 yd placeholder, no action
(43492,0,43492,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1301549 (30 s): no radius or effect source; 5 yd placeholder, no action
(41953,0,41953,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1286215: no radius or effect source; 5 yd placeholder, no action
(42089,0,42089,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1287225: no radius or effect source; 5 yd placeholder, no action
(44182,0,44182,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Howling Maelstrom 1309058: no radius or effect source; 5 yd placeholder, no action
(43381,0,43381,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Grasping Depths 1293212: no radius or effect source; 5 yd placeholder, no action
(43203,0,43203,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Blood Infusion 1293969: no radius or effect source; 5 yd placeholder, no action
(43204,0,43204,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Flame Infusion 1293971: no radius or effect source; 5 yd placeholder, no action
(43207,0,43207,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Shadow Infusion 1293968: no radius or effect source; 5 yd placeholder, no action
(43664,0,43664,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Barbed Bulwark 1303378: no radius or effect source; 5 yd placeholder, no action
(43863,0,43863,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Blast Wave 1305856 (19 s): no radius or effect source; 5 yd placeholder, no action
(44109,0,44109,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Blast Wave 1305856 effect 1: no radius or effect source; 5 yd placeholder, no action
(44028,0,44028,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Noxious Shell 1307612: no radius or effect source; 5 yd placeholder, no action
(44328,0,44328,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,5,5,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Malevolent Resonance 1310732: no radius or effect source; 5 yd placeholder, no action
(37932,0,37932,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,8,8,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Divine Hammer 198034 (Paladin spell of the bots): a player spell the bots cast in the raid; visual only
(38420,0,38420,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,3,3,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0), -- Necrotic Coil 1242174 effect 0 (bot spell): a player spell the bots cast in the raid; visual only
(45050,0,45050,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,1,0,0,3,3,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0); -- Necrotic Coil 1242174 effect 2 (bot spell): a player spell the bots cast in the raid; visual only

INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`,`IsCustom`,`Idx`,`VerticeX`,`VerticeY`,`VerticeTargetX`,`VerticeTargetY`,`VerifiedBuild`) VALUES
(42733,0,0,0,-3,NULL,NULL,0),
(42733,0,1,60,-3,NULL,NULL,0),
(42733,0,2,60,3,NULL,NULL,0),
(42733,0,3,0,3,NULL,NULL,0),
(42841,0,0,0,-5,NULL,NULL,0),
(42841,0,1,45,-5,NULL,NULL,0),
(42841,0,2,45,5,NULL,NULL,0),
(42841,0,3,0,5,NULL,NULL,0);

INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES
(42733,0,0,1293295,2),
(42841,0,0,1294605,2),
(44108,0,0,1309471,2),
(43347,0,0,1299854,0),
(41840,0,0,1285017,2),
(42081,0,0,1288554,2),
(42390,0,0,1288554,2),
(42053,0,0,1288554,2),
(42263,0,0,1288554,2),
(42265,0,0,1288554,2),
(42266,0,0,1288554,2),
(42267,0,0,1288554,2),
(42634,0,0,1292552,2),
(43963,0,0,1292552,2),
(43094,0,0,1296667,2),
(44301,0,0,1310500,2),
(44250,0,0,1310102,2);

-- Part B: the Journal items of The Coiled Altar (JournalEncounter 2883, loot on Zul'jan 257911) and Ula'tek (2895, 268956) that run 1 left out.
-- JournalEncounterItem Flags: 8 = a named weapon of the final bosses (Wowhead lists it on Normal, Heroic, Mythic like the Flags 0 gear): it joins the
-- equal-chance gear group 1; Flags 2 (the mount and the trophies) and Flags 6 (2 and 4) = collectibles at a 1% chance (the mount is guaranteed only on Mythic).
DELETE FROM `creature_loot_template` WHERE (`Entry`=257911 AND `Item` IN (268209,268213,275938)) OR (`Entry`=268956 AND `Item` IN (271093,271092,275658,279125,279127));
INSERT INTO `creature_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(257911,0,268209,0,0,1,1,1,1,'The Coiled Altar - Aman''muso, Warlord''s Vengeance'),
(257911,0,268213,0,0,1,1,1,1,'The Coiled Altar - Maze-roa, Warlord''s Fury'),
(257911,0,275938,1,0,1,0,1,1,'The Coiled Altar - Hex Lord''s Gaze'),
(268956,0,271093,0,0,1,1,1,1,'Ula''tek - Zatha''tek, Breath of Corruption'),
(268956,0,271092,0,0,1,1,1,1,'Ula''tek - Jan''thrazet, the Soul Fang'),
(268956,0,275658,1,0,1,0,1,1,'Ula''tek - Primeval Skyfriend'),
(268956,0,279125,1,0,1,0,1,1,'Ula''tek - The Venomous Abyss Aureate Trophy'),
(268956,0,279127,1,0,1,0,1,1,'Ula''tek - The Venomous Abyss Argent Trophy');
