-- The War Within Recap (questline of the Tome of History): 91843 Harbinger of the Void -> 91864 The War Within Recap, whose
-- objectives play the important quests of the campaign, with the Tome taking the player from place to place.
-- Places: the guide points of RXPReloaded Retail.lua (RestedXP Speed Leveling\a) The War Within Recap) and of quest_poi_points
-- through UiMapAssignment; z = the `.bots floors` surface.
-- Gossip option ids and texts are those of that guide and of ZygorLevelingCommonTWW.lua ("Lorewalking Recap"); menu 91340 is private
-- (retail's menu id is not known).
-- creature 248956 Tome of History (menu 40111); 248948 / 249108 / 252556 are the credits of its conversations.
-- npcflag 1 gossip, 2 questgiver, 16777216 spellclick.

-- Tome of History: Orgrimmar, Silvermoon, Dornogal, the Isle of Dorn beach, Freywold
-- Webbed Victims, Skitterlings and Skitterling Chemists of the Dalaran sewers, Queensguard An'Jak Shabtir, Archmage Khadgar
-- Rubble around the arrival point of Violent Impact
-- 22642 is the phase of the Tranquil Strand's battle, which hides the spawns without a phase there.
DELETE FROM `creature` WHERE `guid` BETWEEN 99604100 AND 99604139;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `PhaseId`) VALUES
(99604100, 248956, 1, 1827, -4455, 109.47, 2.3, 120, 0, 0, 0),
(99604101, 248956, 0, 8449, -4974, 62.01, 0, 120, 0, 0, 0),
(99604102, 248956, 2552, 2855, -2572, 239.13, 3.1, 120, 0, 0, 0),
(99604103, 248956, 2552, 1964, -940, 21.92, 0.8, 120, 0, 0, 22642),
(99604104, 248956, 2552, 1000, -1919, 77.61, 1.2, 120, 0, 0, 0),
(99604110, 219873, 2731, 2275, -1446, 2004.5, 0, 30, 0, 0, 0),
(99604111, 219873, 2731, 2253, -1445, 2004.9, 0, 30, 0, 0, 0),
(99604112, 219873, 2731, 2256, -1462, 2002, 0, 30, 0, 0, 0),
(99604113, 219873, 2731, 2272, -1461, 2002.1, 0, 30, 0, 0, 0),
(99604114, 219873, 2731, 2282, -1488, 2001.4, 0, 30, 0, 0, 0),
(99604115, 219645, 2731, 2264, -1452, 2003.96, 0, 60, 3, 1, 0),
(99604116, 219645, 2731, 2278, -1455, 2001.67, 0, 60, 3, 1, 0),
(99604117, 219645, 2731, 2268, -1476, 2001.48, 0, 60, 3, 1, 0),
(99604118, 219648, 2731, 2272, -1500, 2000.94, 0, 60, 3, 1, 0),
(99604120, 219665, 2731, 2418, -1385, 2032.17, 2.6, 60, 0, 0, 0),
(99604121, 219956, 2731, 2395, -1400, 2031.98, 1.5, 120, 0, 0, 0),
(99604130, 214298, 2552, 2037, -808, -0.8, 0, 15, 0, 0, 22642),
(99604131, 214300, 2552, 2034, -806.3, -0.8, 0, 15, 0, 0, 22642),
(99604132, 214302, 2552, 2034, -809.7, -0.8, 0, 15, 0, 0, 22642);

DELETE FROM `creature_queststarter` WHERE `id`=248956 AND `quest` IN (91843, 91864);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(248956, 91843),
(248956, 91864);

DELETE FROM `creature_questender` WHERE `id`=248956 AND `quest`=91843;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(248956, 91843);

DELETE FROM `quest_template_addon` WHERE `ID`=91864;
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(91864, 91843);

-- Khadgar's Portal
DELETE FROM `gameobject` WHERE `guid` IN (99604100, 99604101);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99604100, 432889, 2731, 2276, -1515.5, 2001.1, 1.5708, 0.707107, 0.707107, 60, 255, 1),
(99604101, 433329, 2731, 2400, -1397, 2032.1, 0, 0, 1, 60, 255, 1);

DELETE FROM `gameobject_questender` WHERE `id`=433329;
INSERT INTO `gameobject_questender` (`id`, `quest`) VALUES
(433329, 80321);

DELETE FROM `gameobject_queststarter` WHERE `id`=433329;
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(433329, 78529);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (432889, 433329);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=248956;
UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=219956;
UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (214298, 214300, 214302, 219873);
UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN (219645, 219648, 219665);

-- The sewers' creatures take the content tuning and modifiers of the siblings above them (219653, 222731).
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=0.045, `DamageModifier`=0.1 WHERE `Entry` IN (219645, 219648);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=0.6, `DamageModifier`=0.3 WHERE `Entry`=219665;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (214298, 214300, 214302, 219873);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(214298, 429488, 1),
(214300, 429488, 1),
(214302, 429488, 1),
(219873, 440240, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=219956;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(219956, 91340);

DELETE FROM `gossip_menu` WHERE `MenuID`=91340;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91340, 1);

DELETE FROM `gossip_menu_option` WHERE (`MenuID`, `OptionID`) IN ((40111, 2), (40111, 3), (40111, 4), (40111, 5), (91340, 0));
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(40111, 135075, 2, 'I wish to learn more about the Harbinger.', 1),
(40111, 135151, 3, 'I wish to learn about the Radiant Song.', 1),
(40111, 135191, 4, 'Take me to the arrival in Dornogal.', 1),
(40111, 136140, 5, 'Look up what happened to gather the stormriders.', 1),
(91340, 124153, 0, 'What do you need me to do?', 1);

-- Player Choice 974 "Which story would you like to hear?"
UPDATE `playerchoice` SET `ScriptName`='playerchoice_war_within_recap' WHERE `ChoiceId`=974;

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 40111, 2), (15, 40111, 3), (15, 40111, 4), (15, 40111, 5), (15, 91340, 0), (18, 214298, 429488), (18, 214300, 429488), (18, 214302, 429488), (18, 219873, 36177), (18, 219873, 440240), (22, 1, 214298), (22, 1, 214300), (22, 1, 214302), (22, 1, 432889), (22, 2, 432889), (22, 2, 433329));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 40111, 2, 0, 0, 9, 0, 91843, 0, 0, 0, 'Tome of History - the Harbinger - 91843 in progress'),
(15, 40111, 3, 0, 0, 9, 0, 91864, 0, 0, 0, 'Tome of History - the Radiant Song - 91864 in progress'),
(15, 40111, 3, 0, 0, 8, 0, 80321, 0, 0, 1, 'Tome of History - the Radiant Song - Departure not rewarded'),
(15, 40111, 4, 0, 0, 9, 0, 91864, 0, 0, 0, 'Tome of History - the arrival in Dornogal - 91864 in progress'),
(15, 40111, 4, 0, 0, 8, 0, 78533, 0, 0, 0, 'Tome of History - the arrival in Dornogal - Secure the Beach rewarded'),
(15, 40111, 4, 0, 0, 8, 0, 78459, 0, 0, 1, 'Tome of History - the arrival in Dornogal - State of the Union not rewarded'),
(15, 40111, 5, 0, 0, 9, 0, 91864, 0, 0, 0, 'Tome of History - the stormriders - 91864 in progress'),
(15, 40111, 5, 0, 0, 8, 0, 78462, 0, 0, 0, 'Tome of History - the stormriders - Echoes of Compassion rewarded'),
(15, 40111, 5, 0, 0, 8, 0, 80022, 0, 0, 1, 'Tome of History - the stormriders - Calling the Stormriders not rewarded'),
(15, 91340, 0, 0, 0, 9, 0, 80321, 0, 0, 0, 'Archmage Khadgar - Departure in progress'),
(18, 214298, 429488, 0, 0, 9, 0, 78529, 0, 0, 0, 'Pile of Rubble - Shove Rocks - Violent Impact in progress'),
(18, 214300, 429488, 0, 0, 9, 0, 78529, 0, 0, 0, 'Rubble - Shove Rocks - Violent Impact in progress'),
(18, 214302, 429488, 0, 0, 9, 0, 78529, 0, 0, 0, 'Rubble - Shove Rocks - Violent Impact in progress'),
(18, 219873, 440240, 0, 0, 9, 0, 79106, 0, 0, 0, 'Webbed Victim - Rupture in progress'),
(22, 1, 214298, 0, 0, 29, 0, 214300, 20, 0, 1, 'Pile of Rubble - free when no other rubble is left'),
(22, 1, 214298, 0, 0, 29, 0, 214302, 20, 0, 1, 'Pile of Rubble - free when no other rubble is left'),
(22, 1, 214300, 0, 0, 29, 0, 214298, 20, 0, 1, 'Rubble - free when no other rubble is left'),
(22, 1, 214300, 0, 0, 29, 0, 214302, 20, 0, 1, 'Rubble - free when no other rubble is left'),
(22, 1, 214302, 0, 0, 29, 0, 214298, 20, 0, 1, 'Rubble - free when no other rubble is left'),
(22, 1, 214302, 0, 0, 29, 0, 214300, 20, 0, 1, 'Rubble - free when no other rubble is left'),
(22, 1, 432889, 1, 0, 9, 0, 79106, 0, 0, 0, 'Sewer Grate - Rupture in progress'),
(22, 2, 432889, 1, 0, 9, 0, 79106, 0, 0, 0, 'Sewer Grate - Rupture in progress'),
(22, 2, 432889, 1, 1, 8, 0, 79106, 0, 0, 0, 'Sewer Grate - Rupture rewarded'),
(22, 2, 433329, 1, 0, 9, 0, 78529, 0, 0, 0, 'Khadgar\'s Portal - Violent Impact in progress');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((219956, 0), (214298, 0), (214300, 0), (214302, 0), (219873, 0), (248956, 0), (432889, 1), (433329, 1), (99604100, 12), (99604101, 12), (99604102, 12), (99604103, 12), (99604104, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(248956, 0, 0, 1, 62, 40111, 2, 72, 0, 0, 7, 0, 0, 0, 0, 'Tome of History - On Gossip Option 2 Selected - Close Gossip'),
(248956, 0, 1, 0, 61, 0, 0, 33, 248948, 0, 7, 0, 0, 0, 0, 'Tome of History - On Link - Quest Credit \'Harbinger of the Void\''),
(248956, 0, 2, 3, 62, 40111, 3, 72, 0, 0, 7, 0, 0, 0, 0, 'Tome of History - On Gossip Option 3 Selected - Close Gossip'),
(248956, 0, 3, 4, 61, 0, 0, 33, 248948, 0, 7, 0, 0, 0, 0, 'Tome of History - On Link - Quest Credit \'The War Within Recap\' (Radiant Song)'),
(248956, 0, 4, 0, 61, 0, 0, 134, 1250082, 2, 7, 0, 0, 0, 0, 'Tome of History - On Link - Invoker Casts \'Teleport to Dalaran\''),
(248956, 0, 5, 6, 62, 40111, 4, 72, 0, 0, 7, 0, 0, 0, 0, 'Tome of History - On Gossip Option 4 Selected - Close Gossip'),
(248956, 0, 6, 7, 61, 0, 0, 33, 249108, 0, 7, 0, 0, 0, 0, 'Tome of History - On Link - Quest Credit \'The War Within Recap\' (Dornogal)'),
(248956, 0, 7, 0, 61, 0, 0, 134, 1249166, 2, 7, 0, 0, 0, 0, 'Tome of History - On Link - Invoker Casts \'Teleport to Coreway\''),
(248956, 0, 8, 9, 62, 40111, 5, 72, 0, 0, 7, 0, 0, 0, 0, 'Tome of History - On Gossip Option 5 Selected - Close Gossip'),
(248956, 0, 9, 10, 61, 0, 0, 33, 252556, 0, 7, 0, 0, 0, 0, 'Tome of History - On Link - Quest Credit \'The War Within Recap\' (Stormriders)'),
(248956, 0, 10, 0, 61, 0, 0, 134, 1256123, 2, 7, 0, 0, 0, 0, 'Tome of History - On Link - Invoker Casts \'Teleport to Rookery Quest\''),
(219956, 0, 0, 1, 62, 91340, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Archmage Khadgar - On Gossip Option 0 Selected - Close Gossip'),
(219956, 0, 1, 0, 61, 0, 0, 33, 230058, 0, 7, 0, 0, 0, 0, 'Archmage Khadgar - On Link - Quest Credit \'Departure\''),
(214298, 0, 0, 0, 8, 429488, 0, 33, 214301, 0, 7, 0, 0, 0, 0, 'Pile of Rubble - On Spellhit \'Shove Rocks\' - Quest Credit \'Violent Impact\''),
(214298, 0, 1, 0, 8, 429488, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Pile of Rubble - On Spellhit \'Shove Rocks\' - Despawn'),
(214300, 0, 0, 0, 8, 429488, 0, 33, 214301, 0, 7, 0, 0, 0, 0, 'Rubble - On Spellhit \'Shove Rocks\' - Quest Credit \'Violent Impact\''),
(214300, 0, 1, 0, 8, 429488, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Rubble - On Spellhit \'Shove Rocks\' - Despawn'),
(214302, 0, 0, 0, 8, 429488, 0, 33, 214301, 0, 7, 0, 0, 0, 0, 'Rubble - On Spellhit \'Shove Rocks\' - Quest Credit \'Violent Impact\''),
(214302, 0, 1, 0, 8, 429488, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Rubble - On Spellhit \'Shove Rocks\' - Despawn'),
(219873, 0, 0, 0, 73, 0, 0, 41, 2500, 0, 1, 0, 0, 0, 0, 'Webbed Victim - On Spellclick - Despawn After \'Freeing from Web\''),
(432889, 1, 0, 0, 64, 0, 0, 33, 219883, 0, 7, 0, 0, 0, 0, 'Sewer Grate - On Gossip Hello - Quest Credit \'Rupture\''),
(432889, 1, 1, 0, 64, 0, 0, 134, 440284, 2, 7, 0, 0, 0, 0, 'Sewer Grate - On Gossip Hello - Invoker Casts \'<DNT> Teleport\''),
(433329, 1, 0, 0, 19, 78529, 0, 62, 2552, 0, 7, 2035, -808, -0.8, 4, 'Khadgar\'s Portal - On Quest \'Violent Impact\' Taken - Teleport To The Isle Of Dorn'),
(433329, 1, 1, 0, 64, 0, 0, 62, 2552, 0, 7, 2035, -808, -0.8, 4, 'Khadgar\'s Portal - On Gossip Hello - Teleport To The Isle Of Dorn'),
(99604100, 12, 0, 0, 46, 0, 0, 33, 214912, 0, 7, 0, 0, 0, 0, 'Dalaran, sewer entrance - On Enter - Quest Credit \'Rupture\''),
(99604101, 12, 0, 1, 46, 0, 0, 33, 219859, 0, 7, 0, 0, 0, 0, 'Dalaran, sewer stairs - On Enter - Quest Credit \'Rupture\''),
(99604101, 12, 1, 0, 61, 0, 0, 33, 227371, 0, 7, 0, 0, 0, 0, 'Dalaran, sewer stairs - On Link - Hidden Quest Credit \'Rupture\' (the webbed victims come after it)'),
(99604102, 12, 0, 0, 46, 0, 0, 33, 219884, 0, 7, 0, 0, 0, 0, 'Dalaran, sewer refuge - On Enter - Quest Credit \'Rupture\''),
(99604103, 12, 0, 0, 46, 0, 0, 33, 222947, 0, 7, 0, 0, 0, 0, 'Dalaran, sewer exit - On Enter - Quest Credit \'Departure\''),
(99604104, 12, 0, 0, 46, 0, 0, 33, 222948, 0, 7, 0, 0, 0, 0, 'Dalaran, stairs to the surface - On Enter - Quest Credit \'Departure\'');

DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99604100 AND 99604104;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99604100, 99604100, 1, 2731, 2264, -1381, 2036.1, 0, 1, 'SmartAreaTriggerAI', 'Dalaran - Rupture, return to the city'),
(99604101, 99604101, 1, 2731, 2274, -1383, 2015.5, 0, 1, 'SmartAreaTriggerAI', 'Dalaran - Rupture, navigate the sewers'),
(99604102, 99604102, 1, 2731, 2386, -1504, 2000.6, 0, 1, 'SmartAreaTriggerAI', 'Dalaran - Rupture, take the citizens to safety'),
(99604103, 99604103, 1, 2731, 2364, -1356, 2004.7, 0, 1, 'SmartAreaTriggerAI', 'Dalaran - Departure, seek a different exit'),
(99604104, 99604104, 1, 2731, 2373, -1304, 2025, 0, 1, 'SmartAreaTriggerAI', 'Dalaran - Departure, return to the surface');

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=1 AND `Id` BETWEEN 99604100 AND 99604104;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Speed`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`) VALUES
(99604100, 1, 99604100, 1, 1, 1, 8, 8, 8, 8, 8, 8),
(99604101, 1, 99604101, 1, 1, 1, 8, 8, 8, 8, 8, 8),
(99604102, 1, 99604102, 1, 1, 1, 10, 10, 8, 10, 10, 8),
(99604103, 1, 99604103, 1, 1, 1, 10, 10, 8, 10, 10, 8),
(99604104, 1, 99604104, 1, 1, 1, 10, 10, 10, 10, 10, 10);

DELETE FROM `areatrigger_template` WHERE `IsCustom`=1 AND `Id` BETWEEN 99604100 AND 99604104;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99604100, 1),
(99604101, 1),
(99604102, 1),
(99604103, 1),
(99604104, 1);

-- 440284 is the teleport of the Sewer Grate's spell 440280, the others are the Tome's.
DELETE FROM `spell_target_position` WHERE `ID` IN (440284, 1249166, 1250082, 1256123);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(440284, 0, 0, 2731, 2386, -1504, 2000.7, 0.4),
(1249166, 0, 0, 2552, 2930, -2371, 266.3, 0),
(1250082, 0, 0, 2731, 2317.2, -1451.4, 2034.5, 5.1),
(1256123, 0, 0, 2552, 2566, -2288, 163, 3.5);

-- A player who dies on map 2731 stays there; without a graveyard of its own the map releases to another continent. The point is an estimate:
-- the client data names no graveyard, and Alleria's first place is where the player arrives.
DELETE FROM `world_safe_locs` WHERE `ID`=99604100;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(99604100, 2731, 2317.2, -1451.4, 2034.5, 5.1, 'Dalaran (The War Within) - Plaza');
DELETE FROM `graveyard_zone` WHERE `ID`=99604100;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(99604100, 15177, 'Dalaran (The War Within) - Plaza');

-- The Tower Fragment on the beach (414919, "Urgent Recovery") spawns in the used state, in which no click opens it.
UPDATE `gameobject` SET `state`=1 WHERE `guid`=10000006 AND `id`=414919;

-- The nerubians of Dalaran are back 60 s after their death: a creature's respawn time runs from the end of its corpse, which lasts 300 s by
-- default. Both values are an estimate.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (219645, 219648, 219653, 219657, 219661, 219662, 219664, 222731);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (219645, 219648, 219653, 219657, 219661, 219662, 219664, 222731);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(219645, 0, 0, 0, 37, 116, 5, 1, 'Skitterling - On AI Init - Corpse Lasts 5 s'),
(219648, 0, 0, 0, 37, 116, 5, 1, 'Skitterling Chemist - On AI Init - Corpse Lasts 5 s'),
(219653, 0, 0, 0, 37, 116, 5, 1, 'Pestilent Drone - On AI Init - Corpse Lasts 5 s'),
(219657, 0, 0, 0, 37, 116, 5, 1, 'Nerubian War-Weaver - On AI Init - Corpse Lasts 5 s'),
(219661, 0, 0, 0, 37, 116, 5, 1, 'Nerubian Venomspitter - On AI Init - Corpse Lasts 5 s'),
(219662, 0, 0, 0, 37, 116, 5, 1, 'Small Threadling - On AI Init - Corpse Lasts 5 s'),
(219664, 0, 0, 0, 37, 116, 5, 1, 'Rampaging Threadling - On AI Init - Corpse Lasts 5 s'),
(222731, 0, 0, 0, 37, 116, 5, 1, 'Nerubian War-Weaver - On AI Init - Corpse Lasts 5 s');

-- The plaza is full of nerubians during "Breach": sixty more beside those of bots_2_data_human_route_quest_creatures.sql, around the points
-- the players pass. Their number and places are an estimate; the heights are the floor's.
DELETE FROM `creature` WHERE `guid` BETWEEN 99604200 AND 99604259;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `PhaseId`) VALUES
(99604200, 219653, 2731, 2231.0, -1473.7, 2036.47, 3.31, 60, 10, 1, 0),
(99604201, 219653, 2731, 2241.2, -1495.0, 2032.91, 4.63, 60, 10, 1, 0),
(99604202, 219653, 2731, 2227.9, -1492.2, 2034.33, 0.28, 60, 10, 1, 0),
(99604203, 219662, 2731, 2231.3, -1462.7, 2036.57, 1.12, 60, 10, 1, 0),
(99604204, 219662, 2731, 2223.9, -1494.3, 2033.08, 4.12, 60, 10, 1, 0),
(99604205, 219662, 2731, 2234.0, -1469.5, 2037.94, 5.4, 60, 10, 1, 0),
(99604206, 219664, 2731, 2224.7, -1511.3, 2032.19, 4.68, 60, 10, 1, 0),
(99604207, 219664, 2731, 2241.3, -1502.3, 2031.98, 1.19, 60, 10, 1, 0),
(99604208, 219657, 2731, 2240.4, -1511.4, 2030.84, 4.52, 60, 0, 0, 0),
(99604209, 219653, 2731, 2255.2, -1505.0, 2031.57, 2.15, 60, 10, 1, 0),
(99604210, 219653, 2731, 2244.6, -1527.0, 2029.81, 0.89, 60, 10, 1, 0),
(99604211, 219653, 2731, 2233.6, -1502.8, 2033.07, 0.63, 60, 10, 1, 0),
(99604212, 219662, 2731, 2297.8, -1505.2, 2030.15, 1.95, 60, 10, 1, 0),
(99604213, 219662, 2731, 2276.1, -1514.0, 2029.72, 5.21, 60, 10, 1, 0),
(99604214, 219662, 2731, 2316.1, -1520.8, 2027.93, 2.21, 60, 10, 1, 0),
(99604215, 219664, 2731, 2310.4, -1510.7, 2029.2, 0.7, 60, 10, 1, 0),
(99604216, 219664, 2731, 2295.1, -1510.7, 2029.62, 4.43, 60, 10, 1, 0),
(99604217, 219657, 2731, 2300.1, -1527.7, 2028.48, 4.15, 60, 0, 0, 0),
(99604218, 219653, 2731, 2309.5, -1500.4, 2030.54, 0.68, 60, 10, 1, 0),
(99604219, 219653, 2731, 2325.5, -1495.7, 2029.2, 2.55, 60, 10, 1, 0),
(99604220, 219653, 2731, 2307.9, -1506.0, 2029.94, 1.2, 60, 10, 1, 0),
(99604221, 219662, 2731, 2316.0, -1509.7, 2028.97, 4.82, 60, 10, 1, 0),
(99604222, 219662, 2731, 2311.9, -1489.8, 2030.17, 0.42, 60, 10, 1, 0),
(99604223, 219662, 2731, 2297.7, -1498.5, 2030.94, 1.47, 60, 10, 1, 0),
(99604224, 219664, 2731, 2275.0, -1474.7, 2034.67, 2.12, 60, 10, 1, 0),
(99604225, 219664, 2731, 2289.2, -1471.7, 2034.7, 5.5, 60, 10, 1, 0),
(99604226, 219657, 2731, 2293.4, -1462.6, 2034.57, 5.28, 60, 0, 0, 0),
(99604227, 219653, 2731, 2290.3, -1487.9, 2034.48, 4.17, 60, 10, 1, 0),
(99604228, 219653, 2731, 2297.0, -1475.3, 2033.91, 4.61, 60, 10, 1, 0),
(99604229, 219653, 2731, 2273.1, -1480.8, 2033.11, 4.0, 60, 10, 1, 0),
(99604230, 219662, 2731, 2300.3, -1370.6, 2037.23, 2.76, 60, 10, 1, 0),
(99604231, 219662, 2731, 2323.0, -1349.8, 2037.89, 3.05, 60, 10, 1, 0),
(99604232, 219662, 2731, 2327.9, -1380.0, 2036.36, 1.91, 60, 10, 1, 0),
(99604233, 219664, 2731, 2316.0, -1375.3, 2036.4, 0.86, 60, 10, 1, 0),
(99604234, 219664, 2731, 2335.4, -1365.7, 2035.8, 4.73, 60, 10, 1, 0),
(99604235, 219657, 2731, 2325.8, -1366.7, 2036.06, 6.12, 60, 0, 0, 0),
(99604236, 219653, 2731, 2300.7, -1377.8, 2036.79, 5.23, 60, 10, 1, 0),
(99604237, 219653, 2731, 2278.2, -1384.9, 2037.02, 0.51, 60, 10, 1, 0),
(99604238, 219653, 2731, 2289.0, -1369.1, 2038.08, 1.81, 60, 10, 1, 0),
(99604239, 219662, 2731, 2310.2, -1374.8, 2036.46, 0.36, 60, 10, 1, 0),
(99604240, 219662, 2731, 2306.3, -1378.9, 2036.61, 3.97, 60, 10, 1, 0),
(99604241, 219662, 2731, 2300.8, -1390.3, 2036.86, 0.48, 60, 10, 1, 0),
(99604242, 219664, 2731, 2272.3, -1389.1, 2038.69, 0.01, 60, 10, 1, 0),
(99604243, 219664, 2731, 2261.3, -1389.2, 2036.57, 3.92, 60, 10, 1, 0),
(99604244, 219657, 2731, 2249.7, -1412.9, 2038.47, 3.74, 60, 0, 0, 0),
(99604245, 219653, 2731, 2257.2, -1382.6, 2037.25, 5.65, 60, 10, 1, 0),
(99604246, 219653, 2731, 2260.7, -1413.6, 2036.75, 2.37, 60, 10, 1, 0),
(99604247, 219653, 2731, 2255.2, -1407.4, 2037.28, 0.16, 60, 10, 1, 0),
(99604248, 219662, 2731, 2233.4, -1399.1, 2039.56, 4.67, 60, 10, 1, 0),
(99604249, 219662, 2731, 2221.0, -1407.4, 2039.0, 0.07, 60, 10, 1, 0),
(99604250, 219662, 2731, 2233.1, -1419.6, 2039.02, 4.21, 60, 10, 1, 0),
(99604251, 219664, 2731, 2231.6, -1410.1, 2039.8, 6.23, 60, 10, 1, 0),
(99604252, 219664, 2731, 2218.7, -1416.4, 2038.99, 1.62, 60, 10, 1, 0),
(99604253, 219657, 2731, 2224.7, -1415.2, 2039.81, 6.17, 60, 0, 0, 0),
(99604254, 219653, 2731, 2264.3, -1447.0, 2037.22, 1.17, 60, 10, 1, 0),
(99604255, 219653, 2731, 2277.1, -1452.3, 2038.62, 3.25, 60, 10, 1, 0),
(99604256, 219653, 2731, 2265.8, -1439.6, 2037.4, 6.02, 60, 10, 1, 0),
(99604257, 219662, 2731, 2259.2, -1423.1, 2037.1, 6.21, 60, 10, 1, 0),
(99604258, 219662, 2731, 2254.6, -1420.9, 2037.38, 0.82, 60, 10, 1, 0),
(99604259, 219662, 2731, 2262.9, -1420.3, 2036.87, 0.23, 60, 10, 1, 0);
