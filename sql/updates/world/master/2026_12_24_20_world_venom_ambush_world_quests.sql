-- The world quests "Prey: Venom Ambush": Coiled Isle 95942, Voidstorm 96588, Harandar 96589, Zul'Aman 96590, Eversong
-- Woods 96591 (task quests, QuestType 3, no quest giver or ender). Each has its own Fresh Blood, Preystalker Ambusher and
-- Venom Shrouded Net, and a bar "Ambush Foiled" filled by ambushers (10), nets (5) and imbued Fresh Blood (2).
-- areatrigger ids 99402201 to 99402205, creature guids 99895000 to 99895199, conversations 992842 and 992843.

-- ---------------------------------------------------------------- areas
-- at_task_quest_area gives the quest on entry. The centre is the quest's area blob in the client (QuestPOIBlob); the radius
-- is the blob's for 95942 and 96589 (150 yards) and an estimate, enclosing every spawn, for the other three.
DELETE FROM `areatrigger_task_quest` WHERE `AreaTriggerId` IN (99402201,99402202,99402203,99402204,99402205) AND `IsCustom` = 1;
INSERT INTO `areatrigger_task_quest` (`AreaTriggerId`, `IsCustom`, `QuestId`, `Comment`) VALUES
(99402201, 1, 95942, 'Prey: Venom Ambush - Coiled Isle'),
(99402202, 1, 96588, 'Prey: Venom Ambush - Voidstorm'),
(99402203, 1, 96589, 'Prey: Venom Ambush - Harandar'),
(99402204, 1, 96590, 'Prey: Venom Ambush - Zul''Aman'),
(99402205, 1, 96591, 'Prey: Venom Ambush - Eversong Woods');
DELETE FROM `areatrigger_template` WHERE `Id` IN (99402201,99402202,99402203,99402204,99402205) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99402201, 1, 1, 0, 24, 0),
(99402202, 1, 1, 0, 24, 0),
(99402203, 1, 1, 0, 24, 0),
(99402204, 1, 1, 0, 24, 0),
(99402205, 1, 1, 0, 24, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99402201,99402202,99402203,99402204,99402205) AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99402201, 1, 99402201, 1, -1, 0, 150, 150, ''),
(99402202, 1, 99402202, 1, -1, 0, 190, 190, ''),
(99402203, 1, 99402203, 1, -1, 0, 150, 150, ''),
(99402204, 1, 99402204, 1, -1, 0, 150, 150, ''),
(99402205, 1, 99402205, 1, -1, 0, 150, 150, '');
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99402201,99402202,99402203,99402204,99402205);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99402201, 99402201, 1, 0, '0', 6171, -12954, 5, 0, 'at_task_quest_area', 'Prey: Venom Ambush 95942 - Coiled Isle'),
(99402202, 99402202, 1, 2771, '0', 2510, 1313, -265, 0, 'at_task_quest_area', 'Prey: Venom Ambush 96588 - Voidstorm'),
(99402203, 99402203, 1, 2694, '0', 700, -1425, 1010, 0, 'at_task_quest_area', 'Prey: Venom Ambush 96589 - Harandar'),
(99402204, 99402204, 1, 0, '0', 3404, -6696, 320, 0, 'at_task_quest_area', 'Prey: Venom Ambush 96590 - Zul''Aman'),
(99402205, 99402205, 1, 0, '0', 5738, -5627, 184, 0, 'at_task_quest_area', 'Prey: Venom Ambush 96591 - Eversong Woods');

-- ---------------------------------------------------------------- creatures
-- Ambusher and net: neutral until attacked (7) and the quests' ContentTuning 5381. The net's health (a quarter) is an estimate.
UPDATE `creature_template` SET `faction` = 7, `AIName` = 'SmartAI' WHERE `entry` IN (263086,265807,266160,266239,266444,263127,265808,266161,266240,266445);
UPDATE `creature_template` SET `npcflag` = 16777216, `AIName` = 'SmartAI' WHERE `entry` IN (263056,265806,266159,266238,266443);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 5381 WHERE `DifficultyID` = 0 AND `Entry` IN (263086,265807,266160,266239,266444,263127,265808,266161,266240,266445);
UPDATE `creature_template_difficulty` SET `HealthModifier` = 0.25 WHERE `DifficultyID` = 0 AND `Entry` IN (263127,265808,266161,266240,266445);

-- An unrevealed ambusher wears Venom Shroud (1289098): an estimate from the spell's name and text, no source links the two.
DELETE FROM `creature_template_addon` WHERE `entry` IN (263086,265807,266160,266239,266444);
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(263086, '1289098'),
(265807, '1289098'),
(266160, '1289098'),
(266239, '1289098'),
(266444, '1289098');

-- Clicking Fresh Blood casts Imbuing (1288903), which gives the Anguish Grenade button; only with the quest in the log.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (263056,265806,266159,266238,266443);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(263056, 1288903, 1, 0),
(265806, 1288903, 1, 0),
(266159, 1288903, 1, 0),
(266238, 1288903, 1, 0),
(266443, 1288903, 1, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (263056,265806,266159,266238,266443);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(18, 263056, 1288903, 0, 0, 9, 0, 95942, 0, 0, 'Fresh Blood: Prey: Venom Ambush in the log'),
(18, 265806, 1288903, 0, 0, 9, 0, 96588, 0, 0, 'Fresh Blood: Prey: Venom Ambush in the log'),
(18, 266159, 1288903, 0, 0, 9, 0, 96589, 0, 0, 'Fresh Blood: Prey: Venom Ambush in the log'),
(18, 266238, 1288903, 0, 0, 9, 0, 96590, 0, 0, 'Fresh Blood: Prey: Venom Ambush in the log'),
(18, 266443, 1288903, 0, 0, 9, 0, 96591, 0, 0, 'Fresh Blood: Prey: Venom Ambush in the log');

-- The ambusher's three lines when it is found out, as they are said on retail.
DELETE FROM `creature_text` WHERE `CreatureID` IN (263086,265807,266160,266239,266444);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `comment`) VALUES
(263086, 0, 0, 'You see me?!', 12, 0, 100, 'Preystalker Ambusher'),
(263086, 0, 1, 'No attack! Only ambush!', 12, 0, 100, 'Preystalker Ambusher'),
(263086, 0, 2, 'Revealed? How?', 12, 0, 100, 'Preystalker Ambusher'),
(265807, 0, 0, 'You see me?!', 12, 0, 100, 'Preystalker Ambusher'),
(265807, 0, 1, 'No attack! Only ambush!', 12, 0, 100, 'Preystalker Ambusher'),
(265807, 0, 2, 'Revealed? How?', 12, 0, 100, 'Preystalker Ambusher'),
(266160, 0, 0, 'You see me?!', 12, 0, 100, 'Preystalker Ambusher'),
(266160, 0, 1, 'No attack! Only ambush!', 12, 0, 100, 'Preystalker Ambusher'),
(266160, 0, 2, 'Revealed? How?', 12, 0, 100, 'Preystalker Ambusher'),
(266239, 0, 0, 'You see me?!', 12, 0, 100, 'Preystalker Ambusher'),
(266239, 0, 1, 'No attack! Only ambush!', 12, 0, 100, 'Preystalker Ambusher'),
(266239, 0, 2, 'Revealed? How?', 12, 0, 100, 'Preystalker Ambusher'),
(266444, 0, 0, 'You see me?!', 12, 0, 100, 'Preystalker Ambusher'),
(266444, 0, 1, 'No attack! Only ambush!', 12, 0, 100, 'Preystalker Ambusher'),
(266444, 0, 2, 'Revealed? How?', 12, 0, 100, 'Preystalker Ambusher');

-- Ambusher: speaks and drops the shroud on aggro. Net: rooted and passive. Fresh Blood: gone 2 seconds after its click
-- (an estimate; the cast takes 1 second).
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (263086,265807,266160,266239,266444,263127,265808,266161,266240,266445,263056,265806,266159,266238,266443);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(263086, 0, 0, 1, 4, 100, 0, 1, 0, 0, 7, 'Preystalker Ambusher - On Aggro - Say Line 0'),
(265807, 0, 0, 1, 4, 100, 0, 1, 0, 0, 7, 'Preystalker Ambusher - On Aggro - Say Line 0'),
(266160, 0, 0, 1, 4, 100, 0, 1, 0, 0, 7, 'Preystalker Ambusher - On Aggro - Say Line 0'),
(266239, 0, 0, 1, 4, 100, 0, 1, 0, 0, 7, 'Preystalker Ambusher - On Aggro - Say Line 0'),
(266444, 0, 0, 1, 4, 100, 0, 1, 0, 0, 7, 'Preystalker Ambusher - On Aggro - Say Line 0'),
(263086, 0, 1, 0, 61, 100, 0, 28, 1289098, 0, 1, 'Preystalker Ambusher - On Aggro - Remove Venom Shroud'),
(265807, 0, 1, 0, 61, 100, 0, 28, 1289098, 0, 1, 'Preystalker Ambusher - On Aggro - Remove Venom Shroud'),
(266160, 0, 1, 0, 61, 100, 0, 28, 1289098, 0, 1, 'Preystalker Ambusher - On Aggro - Remove Venom Shroud'),
(266239, 0, 1, 0, 61, 100, 0, 28, 1289098, 0, 1, 'Preystalker Ambusher - On Aggro - Remove Venom Shroud'),
(266444, 0, 1, 0, 61, 100, 0, 28, 1289098, 0, 1, 'Preystalker Ambusher - On Aggro - Remove Venom Shroud'),
(263127, 0, 0, 1, 37, 100, 0, 8, 0, 0, 1, 'Venom Shrouded Net - On Initialize - Set Reactstate Passive'),
(265808, 0, 0, 1, 37, 100, 0, 8, 0, 0, 1, 'Venom Shrouded Net - On Initialize - Set Reactstate Passive'),
(266161, 0, 0, 1, 37, 100, 0, 8, 0, 0, 1, 'Venom Shrouded Net - On Initialize - Set Reactstate Passive'),
(266240, 0, 0, 1, 37, 100, 0, 8, 0, 0, 1, 'Venom Shrouded Net - On Initialize - Set Reactstate Passive'),
(266445, 0, 0, 1, 37, 100, 0, 8, 0, 0, 1, 'Venom Shrouded Net - On Initialize - Set Reactstate Passive'),
(263127, 0, 1, 0, 61, 100, 0, 103, 1, 0, 1, 'Venom Shrouded Net - On Initialize - Set Rooted'),
(265808, 0, 1, 0, 61, 100, 0, 103, 1, 0, 1, 'Venom Shrouded Net - On Initialize - Set Rooted'),
(266161, 0, 1, 0, 61, 100, 0, 103, 1, 0, 1, 'Venom Shrouded Net - On Initialize - Set Rooted'),
(266240, 0, 1, 0, 61, 100, 0, 103, 1, 0, 1, 'Venom Shrouded Net - On Initialize - Set Rooted'),
(266445, 0, 1, 0, 61, 100, 0, 103, 1, 0, 1, 'Venom Shrouded Net - On Initialize - Set Rooted'),
(263056, 0, 0, 0, 73, 100, 0, 41, 2000, 0, 1, 'Fresh Blood - On Spellclick - Despawn'),
(265806, 0, 0, 0, 73, 100, 0, 41, 2000, 0, 1, 'Fresh Blood - On Spellclick - Despawn'),
(266159, 0, 0, 0, 73, 100, 0, 41, 2000, 0, 1, 'Fresh Blood - On Spellclick - Despawn'),
(266238, 0, 0, 0, 73, 100, 0, 41, 2000, 0, 1, 'Fresh Blood - On Spellclick - Despawn'),
(266443, 0, 0, 0, 73, 100, 0, 41, 2000, 0, 1, 'Fresh Blood - On Spellclick - Despawn');

-- Spawns: the corner points of the quests' objective blobs in the client (QuestPOIPoint), on the ground. The nets of 96591
-- have no blob: their points are estimates. Respawn times and the ambushers' wander distance are estimates.
DELETE FROM `creature` WHERE `guid` BETWEEN 99895000 AND 99895199;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99895000, 263056, 0, '0', 6180, -13036, 4.61, 2.8, 60, 0, 0), -- 95942 Fresh Blood
(99895001, 263056, 0, '0', 6214, -12991, 1.61, 3.5, 60, 0, 0), -- 95942 Fresh Blood
(99895002, 263056, 0, '0', 6237, -12957, 11.13, 4.2, 60, 0, 0), -- 95942 Fresh Blood
(99895003, 263056, 0, '0', 6235, -12941, 10.98, 4.9, 60, 0, 0), -- 95942 Fresh Blood
(99895004, 263056, 0, '0', 6221, -12887, 6.65, 5.6, 60, 0, 0), -- 95942 Fresh Blood
(99895005, 263056, 0, '0', 6213, -12873, 4.92, 0.0, 60, 0, 0), -- 95942 Fresh Blood
(99895006, 263056, 0, '0', 6189, -12867, 1.52, 0.7, 60, 0, 0), -- 95942 Fresh Blood
(99895007, 263056, 0, '0', 6130, -12960, 0.12, 1.4, 60, 0, 0), -- 95942 Fresh Blood
(99895008, 263056, 0, '0', 6128, -12964, 0.55, 2.1, 60, 0, 0), -- 95942 Fresh Blood
(99895009, 263056, 0, '0', 6158, -13026, 2.04, 2.8, 60, 0, 0), -- 95942 Fresh Blood
(99895010, 263086, 0, '0', 6154, -13034, 2.20, 3.5, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895011, 263086, 0, '0', 6216, -12996, 1.30, 4.2, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895012, 263086, 0, '0', 6225, -12986, 4.81, 4.9, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895013, 263086, 0, '0', 6238, -12934, 11.12, 5.6, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895014, 263086, 0, '0', 6233, -12901, 8.67, 0.0, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895015, 263086, 0, '0', 6193, -12863, 3.37, 0.7, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895016, 263086, 0, '0', 6125, -12967, 1.06, 1.4, 60, 6, 1), -- 95942 Preystalker Ambusher
(99895017, 263127, 0, '0', 6167, -13026, 0.60, 2.1, 60, 0, 0), -- 95942 Venom Shrouded Net
(99895018, 263127, 0, '0', 6236, -12990, 3.58, 2.8, 60, 0, 0), -- 95942 Venom Shrouded Net
(99895019, 263127, 0, '0', 6225, -12936, 8.80, 3.5, 60, 0, 0), -- 95942 Venom Shrouded Net
(99895020, 263127, 0, '0', 6198, -12870, 2.27, 4.2, 60, 0, 0), -- 95942 Venom Shrouded Net
(99895021, 263127, 0, '0', 6171, -12948, 1.73, 4.9, 60, 0, 0), -- 95942 Venom Shrouded Net
(99895022, 265806, 2771, '0', 2520, 1165, -269.09, 5.6, 60, 0, 0), -- 96588 Fresh Blood
(99895023, 265806, 2771, '0', 2606, 1293, -265.39, 0.0, 60, 0, 0), -- 96588 Fresh Blood
(99895024, 265806, 2771, '0', 2611, 1322, -264.79, 0.7, 60, 0, 0), -- 96588 Fresh Blood
(99895025, 265806, 2771, '0', 2546, 1415, -272.50, 1.4, 60, 0, 0), -- 96588 Fresh Blood
(99895026, 265806, 2771, '0', 2388, 1402, -253.98, 2.1, 60, 0, 0), -- 96588 Fresh Blood
(99895027, 265806, 2771, '0', 2371, 1393, -252.68, 2.8, 60, 0, 0), -- 96588 Fresh Blood
(99895028, 265806, 2771, '0', 2474, 1212, -270.90, 3.5, 60, 0, 0), -- 96588 Fresh Blood
(99895029, 265807, 2771, '0', 2524, 1176, -270.36, 4.2, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895030, 265807, 2771, '0', 2574, 1199, -268.37, 4.9, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895031, 265807, 2771, '0', 2610, 1315, -264.58, 5.6, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895032, 265807, 2771, '0', 2553, 1407, -272.79, 0.0, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895033, 265807, 2771, '0', 2448, 1461, -258.37, 0.7, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895034, 265807, 2771, '0', 2374, 1387, -253.06, 1.4, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895035, 265807, 2771, '0', 2473, 1221, -272.07, 2.1, 60, 6, 1), -- 96588 Preystalker Ambusher
(99895036, 265808, 2771, '0', 2522, 1180, -271.73, 2.8, 60, 0, 0), -- 96588 Venom Shrouded Net
(99895037, 265808, 2771, '0', 2560, 1200, -272.59, 3.5, 60, 0, 0), -- 96588 Venom Shrouded Net
(99895038, 265808, 2771, '0', 2578, 1269, -270.60, 4.2, 60, 0, 0), -- 96588 Venom Shrouded Net
(99895039, 265808, 2771, '0', 2454, 1457, -258.96, 4.9, 60, 0, 0), -- 96588 Venom Shrouded Net
(99895040, 265808, 2771, '0', 2381, 1391, -253.43, 5.6, 60, 0, 0), -- 96588 Venom Shrouded Net
(99895041, 265808, 2771, '0', 2480, 1222, -272.06, 0.0, 60, 0, 0), -- 96588 Venom Shrouded Net
(99895042, 266159, 2694, '0', 692, -1496, 1007.68, 0.7, 60, 0, 0), -- 96589 Fresh Blood
(99895043, 266159, 2694, '0', 760, -1487, 1027.49, 1.4, 60, 0, 0), -- 96589 Fresh Blood
(99895044, 266159, 2694, '0', 807, -1473, 1039.82, 2.1, 60, 0, 0), -- 96589 Fresh Blood
(99895045, 266159, 2694, '0', 754, -1354, 1028.62, 2.8, 60, 0, 0), -- 96589 Fresh Blood
(99895046, 266159, 2694, '0', 590, -1376, 985.45, 3.5, 60, 0, 0), -- 96589 Fresh Blood
(99895047, 266159, 2694, '0', 601, -1397, 987.98, 4.2, 60, 0, 0), -- 96589 Fresh Blood
(99895048, 266159, 2694, '0', 633, -1445, 995.82, 4.9, 60, 0, 0), -- 96589 Fresh Blood
(99895049, 266160, 2694, '0', 680, -1499, 1005.20, 5.6, 60, 6, 1), -- 96589 Preystalker Ambusher
(99895050, 266160, 2694, '0', 812, -1463, 1041.42, 0.0, 60, 6, 1), -- 96589 Preystalker Ambusher
(99895051, 266160, 2694, '0', 744, -1383, 1022.41, 0.7, 60, 6, 1), -- 96589 Preystalker Ambusher
(99895052, 266160, 2694, '0', 633, -1336, 992.37, 1.4, 60, 6, 1), -- 96589 Preystalker Ambusher
(99895053, 266160, 2694, '0', 589, -1387, 985.96, 2.1, 60, 6, 1), -- 96589 Preystalker Ambusher
(99895054, 266160, 2694, '0', 652, -1471, 1002.35, 2.8, 60, 6, 1), -- 96589 Preystalker Ambusher
(99895055, 266161, 2694, '0', 686, -1491, 1005.57, 3.5, 60, 0, 0), -- 96589 Venom Shrouded Net
(99895056, 266161, 2694, '0', 777, -1428, 1031.87, 4.2, 60, 0, 0), -- 96589 Venom Shrouded Net
(99895057, 266161, 2694, '0', 747, -1378, 1023.75, 4.9, 60, 0, 0), -- 96589 Venom Shrouded Net
(99895058, 266161, 2694, '0', 669, -1409, 998.66, 5.6, 60, 0, 0), -- 96589 Venom Shrouded Net
(99895059, 266161, 2694, '0', 653, -1463, 1000.99, 0.0, 60, 0, 0), -- 96589 Venom Shrouded Net
(99895060, 266238, 0, '0', 3361, -6768, 320.13, 0.7, 60, 0, 0), -- 96590 Fresh Blood
(99895061, 266238, 0, '0', 3506, -6750, 311.78, 1.4, 60, 0, 0), -- 96590 Fresh Blood
(99895062, 266238, 0, '0', 3474, -6621, 322.97, 2.1, 60, 0, 0), -- 96590 Fresh Blood
(99895063, 266238, 0, '0', 3460, -6612, 322.92, 2.8, 60, 0, 0), -- 96590 Fresh Blood
(99895064, 266238, 0, '0', 3365, -6614, 328.77, 3.5, 60, 0, 0), -- 96590 Fresh Blood
(99895065, 266238, 0, '0', 3299, -6729, 319.65, 4.2, 60, 0, 0), -- 96590 Fresh Blood
(99895066, 266238, 0, '0', 3307, -6739, 318.99, 4.9, 60, 0, 0), -- 96590 Fresh Blood
(99895067, 266239, 0, '0', 3372, -6772, 319.05, 5.6, 60, 6, 1), -- 96590 Preystalker Ambusher
(99895068, 266239, 0, '0', 3507, -6745, 312.38, 0.0, 60, 6, 1), -- 96590 Preystalker Ambusher
(99895069, 266239, 0, '0', 3475, -6629, 323.81, 0.7, 60, 6, 1), -- 96590 Preystalker Ambusher
(99895070, 266239, 0, '0', 3359, -6618, 329.64, 1.4, 60, 6, 1), -- 96590 Preystalker Ambusher
(99895071, 266239, 0, '0', 3311, -6724, 320.23, 2.1, 60, 6, 1), -- 96590 Preystalker Ambusher
(99895072, 266240, 0, '0', 3496, -6740, 310.04, 2.8, 60, 0, 0), -- 96590 Venom Shrouded Net
(99895073, 266240, 0, '0', 3459, -6701, 313.41, 3.5, 60, 0, 0), -- 96590 Venom Shrouded Net
(99895074, 266240, 0, '0', 3412, -6682, 315.73, 4.2, 60, 0, 0), -- 96590 Venom Shrouded Net
(99895075, 266240, 0, '0', 3343, -6695, 315.54, 4.9, 60, 0, 0), -- 96590 Venom Shrouded Net
(99895076, 266240, 0, '0', 3313, -6731, 318.46, 5.6, 60, 0, 0), -- 96590 Venom Shrouded Net
(99895077, 266443, 0, '0', 5819, -5673, 191.13, 0.0, 60, 0, 0), -- 96591 Fresh Blood
(99895078, 266443, 0, '0', 5848, -5652, 187.88, 0.7, 60, 0, 0), -- 96591 Fresh Blood
(99895079, 266443, 0, '0', 5775, -5594, 176.71, 1.4, 60, 0, 0), -- 96591 Fresh Blood
(99895080, 266443, 0, '0', 5670, -5574, 183.60, 2.1, 60, 0, 0), -- 96591 Fresh Blood
(99895081, 266443, 0, '0', 5655, -5585, 182.72, 2.8, 60, 0, 0), -- 96591 Fresh Blood
(99895082, 266443, 0, '0', 5651, -5642, 179.37, 3.5, 60, 0, 0), -- 96591 Fresh Blood
(99895083, 266443, 0, '0', 5657, -5652, 180.31, 4.2, 60, 0, 0), -- 96591 Fresh Blood
(99895084, 266444, 0, '0', 5800, -5681, 192.67, 4.9, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895085, 266444, 0, '0', 5828, -5665, 188.42, 5.6, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895086, 266444, 0, '0', 5843, -5655, 187.37, 0.0, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895087, 266444, 0, '0', 5840, -5645, 187.38, 0.7, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895088, 266444, 0, '0', 5702, -5587, 186.37, 1.4, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895089, 266444, 0, '0', 5676, -5580, 186.55, 2.1, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895090, 266444, 0, '0', 5664, -5582, 185.32, 2.8, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895091, 266444, 0, '0', 5643, -5640, 179.80, 3.5, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895092, 266444, 0, '0', 5650, -5649, 179.31, 4.2, 60, 6, 1), -- 96591 Preystalker Ambusher
(99895093, 266445, 0, '0', 5790, -5640, 185.65, 4.9, 60, 0, 0), -- 96591 Venom Shrouded Net
(99895094, 266445, 0, '0', 5760, -5620, 181.20, 5.6, 60, 0, 0), -- 96591 Venom Shrouded Net
(99895095, 266445, 0, '0', 5735, -5600, 176.91, 0.0, 60, 0, 0), -- 96591 Venom Shrouded Net
(99895096, 266445, 0, '0', 5710, -5620, 178.31, 0.7, 60, 0, 0), -- 96591 Venom Shrouded Net
(99895097, 266445, 0, '0', 5690, -5640, 181.01, 1.4, 60, 0, 0); -- 96591 Venom Shrouded Net

-- ---------------------------------------------------------------- Astalor's lines
-- ConversationLine 92842 "Something's off. I suspect an ambush. Smoke them out!" when the quest starts and 92843 "They
-- thought they could get the better of us? Ha!" when it is complete. The conversation ids are the project's own.
DELETE FROM `conversation_template` WHERE `Id` IN (992842, 992843);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `TextureKitId`, `Flags`, `ScriptName`, `VerifiedBuild`) VALUES
(992842, 92842, 0, 0, '', 0),
(992843, 92843, 0, 0, '', 0);
DELETE FROM `conversation_line_template` WHERE `Id` IN (92842, 92843);
INSERT INTO `conversation_line_template` (`Id`, `UiCameraID`, `ActorIdx`, `Flags`, `ChatType`, `VerifiedBuild`) VALUES
(92842, 0, 0, 0, 0, 0),
(92843, 0, 0, 0, 0, 0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (992842, 992843);
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(992842, 992842, 0, 0, 246231, 136163, 0, 0, 0),
(992843, 992843, 0, 0, 246231, 136163, 0, 0, 0);
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(95942, 'SmartQuest'),
(96588, 'SmartQuest'),
(96589, 'SmartQuest'),
(96590, 'SmartQuest'),
(96591, 'SmartQuest')
ON DUPLICATE KEY UPDATE `ScriptName` = 'SmartQuest';
DELETE FROM `smart_scripts` WHERE `source_type` = 5 AND `entryorguid` IN (95942,96588,96589,96590,96591);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_flags`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(95942, 5, 0, 0, 47, 100, 0, 143, 992842, 0, 7, 'Prey: Venom Ambush - On Accepted - Conversation 992842'),
(95942, 5, 1, 0, 49, 100, 0, 143, 992843, 0, 7, 'Prey: Venom Ambush - On Completion - Conversation 992843'),
(96588, 5, 0, 0, 47, 100, 0, 143, 992842, 0, 7, 'Prey: Venom Ambush - On Accepted - Conversation 992842'),
(96588, 5, 1, 0, 49, 100, 0, 143, 992843, 0, 7, 'Prey: Venom Ambush - On Completion - Conversation 992843'),
(96589, 5, 0, 0, 47, 100, 0, 143, 992842, 0, 7, 'Prey: Venom Ambush - On Accepted - Conversation 992842'),
(96589, 5, 1, 0, 49, 100, 0, 143, 992843, 0, 7, 'Prey: Venom Ambush - On Completion - Conversation 992843'),
(96590, 5, 0, 0, 47, 100, 0, 143, 992842, 0, 7, 'Prey: Venom Ambush - On Accepted - Conversation 992842'),
(96590, 5, 1, 0, 49, 100, 0, 143, 992843, 0, 7, 'Prey: Venom Ambush - On Completion - Conversation 992843'),
(96591, 5, 0, 0, 47, 100, 0, 143, 992842, 0, 7, 'Prey: Venom Ambush - On Accepted - Conversation 992842'),
(96591, 5, 1, 0, 49, 100, 0, 143, 992843, 0, 7, 'Prey: Venom Ambush - On Completion - Conversation 992843');
