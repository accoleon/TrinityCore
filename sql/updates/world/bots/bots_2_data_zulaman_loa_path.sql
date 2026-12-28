-- Zul'Aman campaign, the temples of Akil'zon, Halazzi and Jan'alai: De Ancient Path (86655), Brutal Feast (86656), Test of Conviction
-- (86809), Shadebasin Watch (86657), Breaching the Mist (86659) and The Riddled Speaker (86808).
-- A Hash'ey Shrine is lit by clicking its Ancient Incense, once for each player: the spell marks the shrine and its hit gives the count.
-- A Gnarldin head counts when it is placed at its own spot, once for each player.
-- A jump from the temple ledge counts in the air below it, and the player is set down beside Zul'jarra in the temple.
-- Shrine positions are the points of the guides; their heights come from the terrain, that of shrine 04 from the creatures beside it.
-- Estimates: those heights, the arrival radius (20 yd, 10 yd on the ledge), the place and size of the jump's trigger and the way back.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99864020);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `Comment`) VALUES
(99864020, 99864020, 1, 0, 3606.0, -8191.9, 750.0, 0, 1, 'Test of Conviction (86809) - The air below the temple ledge');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99864020);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99864020, 1, 99864020, 1, 28, 28, 'SmartAreaTriggerAI');

DELETE FROM `areatrigger_template` WHERE `Id` IN (99864020);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99864020, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((18, 244965, 1259222, 0), (18, 249321, 1248807, 0), (18, 249323, 1248820, 0), (18, 249326, 1248822, 0), (18, 249335, 1248900, 0), (18, 249344, 1248948, 0), (18, 249371, 1248990, 0), (18, 249372, 1248995, 0), (18, 249375, 1248998, 0), (18, 249377, 1249004, 0), (18, 249379, 1249007, 0), (22, 1, 236162, 0), (22, 1, 244422, 0), (22, 1, 244438, 0), (22, 1, 244991, 0), (22, 1, 99864020, 12));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(18, 249321, 1248807, 0, 0, 47, 0, 86655, 8, 0, 'Eagle Hash\'ey Shrine 01 - lit only on quest 86655'),
(18, 249321, 1248807, 0, 0, 48, 0, 462230, 0, 0, 'Eagle Hash\'ey Shrine 01 - lit once'),
(18, 249323, 1248820, 0, 0, 47, 0, 86655, 8, 0, 'Eagle Hash\'ey Shrine 02 - lit only on quest 86655'),
(18, 249323, 1248820, 0, 0, 48, 0, 462231, 0, 0, 'Eagle Hash\'ey Shrine 02 - lit once'),
(18, 249326, 1248822, 0, 0, 47, 0, 86655, 8, 0, 'Eagle Hash\'ey Shrine 03 - lit only on quest 86655'),
(18, 249326, 1248822, 0, 0, 48, 0, 462232, 0, 0, 'Eagle Hash\'ey Shrine 03 - lit once'),
(18, 249335, 1248900, 0, 0, 47, 0, 86655, 8, 0, 'Eagle Hash\'ey Shrine 04 - lit only on quest 86655'),
(18, 249335, 1248900, 0, 0, 48, 0, 462234, 0, 0, 'Eagle Hash\'ey Shrine 04 - lit once'),
(18, 249344, 1248948, 0, 0, 47, 0, 86655, 8, 0, 'Final Eagle Hash\'ey Shrine - lit only on quest 86655'),
(18, 249344, 1248948, 0, 0, 48, 0, 461920, 0, 0, 'Final Eagle Hash\'ey Shrine - lit once'),
(18, 249371, 1248990, 0, 0, 47, 0, 86659, 8, 0, 'First Lynx Hash\'ey Shrine - lit only on quest 86659'),
(18, 249371, 1248990, 0, 0, 48, 0, 462070, 0, 0, 'First Lynx Hash\'ey Shrine - lit once'),
(18, 249372, 1248995, 0, 0, 47, 0, 86659, 8, 0, 'Lynx Hash\'ey Shrine 01 - lit only on quest 86659'),
(18, 249372, 1248995, 0, 0, 48, 0, 462238, 0, 0, 'Lynx Hash\'ey Shrine 01 - lit once'),
(18, 249375, 1248998, 0, 0, 47, 0, 86659, 8, 0, 'Lynx Hash\'ey Shrine 02 - lit only on quest 86659'),
(18, 249375, 1248998, 0, 0, 48, 0, 462239, 0, 0, 'Lynx Hash\'ey Shrine 02 - lit once'),
(18, 249377, 1249004, 0, 0, 47, 0, 86659, 8, 0, 'Lynx Hash\'ey Shrine 03 - lit only on quest 86659'),
(18, 249377, 1249004, 0, 0, 48, 0, 462240, 0, 0, 'Lynx Hash\'ey Shrine 03 - lit once'),
(18, 249379, 1249007, 0, 0, 47, 0, 86659, 8, 0, 'Final Lynx Hash\'ey Shrine - lit only on quest 86659'),
(18, 249379, 1249007, 0, 0, 48, 0, 462071, 0, 0, 'Final Lynx Hash\'ey Shrine - lit once'),
(18, 244965, 1259222, 0, 0, 47, 0, 86656, 8, 0, 'Sack of Gnarldin Heads - opened only on quest 86656'),
(18, 244965, 1259222, 0, 0, 48, 0, 465822, 0, 0, 'Sack of Gnarldin Heads - opened once'),
(22, 1, 244422, 0, 0, 47, 0, 86656, 8, 0, 'Zul\'jarra - arrival credit only on quest 86656'),
(22, 1, 244991, 0, 0, 47, 0, 86809, 8, 0, 'Zul\'jarra on the ledge - arrival credit only on quest 86809'),
(22, 1, 244438, 0, 0, 47, 0, 86657, 8, 0, 'Zul\'jarra - arrival credit only on quest 86657'),
(22, 1, 236162, 0, 0, 47, 0, 86808, 8, 0, 'Zul\'jarra - arrival credit only on quest 86808'),
(22, 1, 99864020, 12, 0, 48, 0, 463981, 0, 1, 'Temple jump - only after the ledge was reached'),
(22, 1, 99864020, 12, 0, 48, 0, 461608, 0, 0, 'Temple jump - counts once');

DELETE FROM `creature` WHERE `guid` IN (99864000, 99864001, 99864002, 99864003, 99864004, 99864005, 99864006, 99864007, 99864008, 99864009, 99864010, 99864011);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99864000, 249321, 4072.0, -8590.1, 231.3, 0, 30),
(99864001, 249323, 3895.4, -8676.9, 272.9, 0, 30),
(99864002, 249326, 3749.8, -8585.6, 366.5, 0, 30),
(99864003, 249335, 3946.7, -8445.1, 305.9, 0, 30),
(99864004, 249344, 3763.5, -8286.7, 466.5, 0, 30),
(99864005, 249371, 6146.0, -6815.3, 236.2, 0, 30),
(99864006, 249372, 6242.4, -6630.3, 259.3, 0, 30),
(99864007, 249375, 6455.2, -6760.5, 270.0, 0, 30),
(99864008, 249377, 6389.4, -6681.5, 271.7, 0, 30),
(99864009, 249379, 6353.7, -6580.0, 272.5, 0, 30),
(99864010, 244965, 3463.4, -8331.5, 794.5, 0, 30),
(99864011, 244991, 3586.76, -8213.57, 771.637, 0.789, 300);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (249321, 249323, 249326, 249335, 249372, 249375, 249377);
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry` IN (244965, 249344, 249371, 249379);
UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry` IN (236162, 244422, 244438);
UPDATE `creature_template` SET `npcflag`=0, `AIName`='SmartAI' WHERE `entry` IN (244991);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (244965, 249321, 249323, 249326, 249335, 249344, 249371, 249372, 249375, 249377, 249379);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(249321, 1248807, 1, 0),
(249323, 1248820, 1, 0),
(249326, 1248822, 1, 0),
(249335, 1248900, 1, 0),
(249344, 1248948, 1, 0),
(249371, 1248990, 1, 0),
(249372, 1248995, 1, 0),
(249375, 1248998, 1, 0),
(249377, 1249004, 1, 0),
(249379, 1249007, 1, 0),
(244965, 1259222, 1, 0);

DELETE FROM `quest_template_addon` WHERE `ID` IN (86656, 86657, 86658, 86659, 86660, 86661, 86663, 86664, 86665, 86666, 86808, 86809, 90772, 92084);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(86656, 86655),
(86809, 86656),
(86657, 86809),
(86658, 86657),
(86660, 86657),
(86659, 86658),
(92084, 86659),
(86661, 92084),
(86808, 86661),
(86663, 86808),
(86664, 86663),
(86665, 86664),
(90772, 86665),
(86666, 90772);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((236162, 0), (244422, 0), (244438, 0), (244991, 0), (249321, 0), (249323, 0), (249326, 0), (249335, 0), (249372, 0), (249375, 0), (249377, 0), (99864020, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(249321, 0, 0, 0, 8, 1248807, 0, 0, 0, 0, 85, 1239561, 2, 7, 'Eagle Hash\'ey Shrine 01 - On spell hit - The player casts the credit of the lit shrine'),
(249323, 0, 0, 0, 8, 1248820, 0, 0, 0, 0, 85, 1239561, 2, 7, 'Eagle Hash\'ey Shrine 02 - On spell hit - The player casts the credit of the lit shrine'),
(249326, 0, 0, 0, 8, 1248822, 0, 0, 0, 0, 85, 1239561, 2, 7, 'Eagle Hash\'ey Shrine 03 - On spell hit - The player casts the credit of the lit shrine'),
(249335, 0, 0, 0, 8, 1248900, 0, 0, 0, 0, 85, 1239561, 2, 7, 'Eagle Hash\'ey Shrine 04 - On spell hit - The player casts the credit of the lit shrine'),
(249372, 0, 0, 0, 8, 1248995, 0, 0, 0, 0, 85, 1239624, 2, 7, 'Lynx Hash\'ey Shrine 01 - On spell hit - The player casts the credit of the lit shrine'),
(249375, 0, 0, 0, 8, 1248998, 0, 0, 0, 0, 85, 1239624, 2, 7, 'Lynx Hash\'ey Shrine 02 - On spell hit - The player casts the credit of the lit shrine'),
(249377, 0, 0, 0, 8, 1249004, 0, 0, 0, 0, 85, 1239624, 2, 7, 'Lynx Hash\'ey Shrine 03 - On spell hit - The player casts the credit of the lit shrine'),
(244422, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 236138, 0, 7, 'Zul\'jarra - A player on quest 86656 within 20 yd - Arrival credit'),
(244991, 0, 0, 0, 10, 1, 10, 1000, 1000, 1, 33, 244991, 0, 7, 'Zul\'jarra on the ledge - A player on quest 86809 within 10 yd - Arrival credit'),
(244438, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 236148, 0, 7, 'Zul\'jarra - A player on quest 86657 within 20 yd - Arrival credit'),
(236162, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 245483, 0, 7, 'Zul\'jarra - A player on quest 86808 within 20 yd - Arrival credit'),
(99864020, 12, 0, 1, 46, 0, 0, 0, 0, 0, 85, 1237296, 2, 7, 'Temple jump - On enter - The player casts the credit of the jump');
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(99864020, 12, 1, 0, 61, 62, 0, 7, 3467.5, -8325, 795, 4.2, 'Temple jump - On link - The player is set down in the temple');

UPDATE `gameobject_template` SET `Data10`=1223556, `Data20`=1, `AIName`='', `ScriptName`='go_zulaman_gnarldin_head' WHERE `entry` IN (539214, 544089, 546885);
