-- Flickering Hope (86840) and Relics of Paladins Past (86841): the Scourge around Light's Hope Chapel, the five relics of the
-- Sanctum of Light and the dialogue of both quests. The order of the lines is that of retail videos of the two quests; the texts and
-- their chains are the client's ConversationLine rows. A conversation id is the id of its first line + 900000: the client data
-- holds no conversation ids for these lines.

-- The Scourge exists only for a player whose quest is not complete yet. The phase is a cosmetic one of the client data, so the
-- player goes on seeing the unphased world; which phase retail uses is not known (estimate).
DELETE FROM `phase_name` WHERE `ID` = 26903;
INSERT INTO `phase_name` (`ID`, `Name`) VALUES (26903, 'Cosmetic: See the Scourge at Light''s Hope Chapel');
DELETE FROM `phase_area` WHERE `PhaseId` = 26903;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(139, 26903, 'Cosmetic: See the Scourge at Light''s Hope Chapel: Flickering Hope 86840 in progress');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 26903;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(26, 26903, 139, 47, 86840, 8, 'Apply Phase 26903 if quest 86840 is in progress');

-- Level band, faction, spawn points, respawn and wander distance are estimates: the points lie inside the quest's map area, around the
-- places the guides send the player to, away from Lord Maxwell Tyrosus, on the navmesh floor.
UPDATE `creature_template` SET `faction` = 21 WHERE `entry` IN (237731, 237739);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2718 WHERE `Entry` IN (237731, 237739) AND `ContentTuningID` = 0;
-- A Scourge Remnant fills the bar by its own 3 percent only: in a retail video a kill moves the bar from 5 to 8. A kill credit for the
-- Ravaging Abomination's entry on top fills the bar before the last hidden count of 23 kills, and the quest stays incomplete.
UPDATE `creature_template` SET `KillCredit1` = 0 WHERE `entry` = 237739 AND `KillCredit1` = 237731;
DELETE FROM `creature` WHERE `guid` BETWEEN 99402070 AND 99402099;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99402070, 237731, 0, '0', 26903, 2200.22, -5299.52, 87.50, 4.09, 20, 5, 1),
(99402071, 237739, 0, '0', 26903, 2205.06, -5309.03, 88.40, 1.40, 20, 5, 1),
(99402072, 237739, 0, '0', 26903, 2189.37, -5318.19, 92.95, 3.62, 20, 5, 1),
(99402073, 237739, 0, '0', 26903, 2187.10, -5292.63, 87.52, 0.29, 20, 5, 1),
(99402074, 237739, 0, '0', 26903, 2196.65, -5288.75, 87.11, 1.13, 20, 5, 1),
(99402075, 237731, 0, '0', 26903, 2142.91, -5239.78, 76.29, 2.34, 20, 5, 1),
(99402076, 237731, 0, '0', 26903, 2151.11, -5234.20, 76.76, 0.37, 20, 5, 1),
(99402077, 237739, 0, '0', 26903, 2158.99, -5218.99, 77.76, 2.69, 20, 5, 1),
(99402078, 237739, 0, '0', 26903, 2149.93, -5221.08, 77.47, 2.85, 20, 5, 1),
(99402079, 237739, 0, '0', 26903, 2165.87, -5243.91, 80.84, 1.81, 20, 5, 1),
(99402080, 237731, 0, '0', 26903, 2391.97, -5189.64, 74.55, 2.63, 20, 5, 1),
(99402081, 237739, 0, '0', 26903, 2383.34, -5188.74, 75.08, 4.20, 20, 5, 1),
(99402082, 237739, 0, '0', 26903, 2388.13, -5201.69, 74.12, 5.50, 20, 5, 1),
(99402083, 237739, 0, '0', 26903, 2381.24, -5175.35, 75.29, 3.73, 20, 5, 1),
(99402084, 237739, 0, '0', 26903, 2397.17, -5205.12, 75.40, 2.98, 20, 5, 1),
(99402085, 237731, 0, '0', 26903, 2379.92, -5243.45, 78.64, 4.41, 20, 5, 1),
(99402086, 237731, 0, '0', 26903, 2369.99, -5255.85, 80.90, 5.16, 20, 5, 1),
(99402087, 237739, 0, '0', 26903, 2370.29, -5236.11, 81.07, 5.55, 20, 5, 1),
(99402088, 237739, 0, '0', 26903, 2380.22, -5230.10, 78.09, 2.25, 20, 5, 1),
(99402089, 237739, 0, '0', 26903, 2399.25, -5233.92, 78.09, 4.90, 20, 5, 1),
(99402090, 237731, 0, '0', 26903, 2233.64, -5176.78, 75.16, 2.46, 20, 5, 1),
(99402091, 237739, 0, '0', 26903, 2218.17, -5162.17, 74.53, 3.98, 20, 5, 1),
(99402092, 237739, 0, '0', 26903, 2225.83, -5163.42, 74.83, 1.31, 20, 5, 1),
(99402093, 237739, 0, '0', 26903, 2234.50, -5152.85, 74.08, 6.24, 20, 5, 1),
(99402094, 237739, 0, '0', 26903, 2211.03, -5162.60, 72.95, 0.54, 20, 5, 1),
(99402095, 237731, 0, '0', 26903, 2307.07, -5159.72, 71.16, 1.66, 20, 5, 1),
(99402096, 237731, 0, '0', 26903, 2302.72, -5170.06, 71.16, 0.15, 20, 5, 1),
(99402097, 237739, 0, '0', 26903, 2311.41, -5168.67, 71.16, 0.92, 20, 5, 1),
(99402098, 237739, 0, '0', 26903, 2296.67, -5165.92, 71.16, 3.32, 20, 5, 1),
(99402099, 237739, 0, '0', 26903, 2302.84, -5148.45, 71.16, 6.19, 20, 5, 1);

-- The relics. Each is a chest with personal loot; the loot holds its relic. Places are the guides' coordinates; the height is
-- that of the floor. Retail lays each relic on a stone table, which is not spawned: its model is not known.
DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (131690, 131707, 131706, 131705, 131704);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(131690, 0, 237518, 100, 1, 1, 0, 1, 1, NULL),
(131707, 0, 237513, 100, 1, 1, 0, 1, 1, NULL),
(131706, 0, 237574, 100, 1, 1, 0, 1, 1, NULL),
(131705, 0, 237573, 100, 1, 1, 0, 1, 1, NULL),
(131704, 0, 237519, 100, 1, 1, 0, 1, 1, NULL);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99475570 AND 99475574;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475570, 508705, 0, '0', 2483.40, -5421.20, 47.05, 0, 0, 1, 10, 255, 1),
(99475571, 523388, 0, '0', 2441.00, -5464.90, 47.05, 0, 0, 1, 10, 255, 1),
(99475572, 523389, 0, '0', 2469.30, -5491.10, 47.05, 0, 0, 1, 10, 255, 1),
(99475573, 523390, 0, '0', 2495.80, -5502.40, 51.66, 0, 0, 1, 10, 255, 1),
(99475574, 523391, 0, '0', 2523.30, -5473.60, 51.66, 0, 0, 1, 10, 255, 1);

-- Credits of 86841 by place: into the chapel, out of the Hall of Champions, out through the chapel door, back at Lord Maxwell
-- Tyrosus. The door's second credit is a sequenced objective: it counts only once the relics are held, and the credit at Tyrosus
-- is sequenced after it. In a retail video the chapel credit comes inside the chapel, near 2302 -5337, not at its door; the radii
-- are estimates.
DELETE FROM `areatrigger` WHERE `SpawnId` IN (99880010, 99880011, 99880012);
DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99880010, 99880011, 99880012) AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` IN (99880010, 99880011, 99880012) AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99880010, 1, 0, 0, 0, 0),
(99880011, 1, 0, 0, 0, 0),
(99880012, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880010, 1, 99880010, 1, 0, -1, 0, 8, 8, 'SmartAreaTriggerAI'),
(99880011, 1, 99880011, 1, 0, -1, 0, 14, 14, 'SmartAreaTriggerAI'),
(99880012, 1, 99880012, 1, 0, -1, 0, 12, 12, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880010, 99880010, 1, 0, '0', 2298.00, -5336.00, 90.09, 0, 'SmartAreaTriggerAI', 'Relics of Paladins Past - chapel entry'),
(99880011, 99880011, 1, 0, '0', 2432.00, -5416.00, 49.26, 0, 'SmartAreaTriggerAI', 'Relics of Paladins Past - on the way out of the Hall of Champions'),
(99880012, 99880012, 1, 0, '0', 2260.70, -5259.30, 80.01, 0, 'SmartAreaTriggerAI', 'Relics of Paladins Past - back at Lord Maxwell Tyrosus');
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (99880010, 99880011, 99880012) AND `source_type` = 12;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(99880010, 12, 0, 0, 46, 0, 100, 0, 0, 33, 246279, 0, 7, 'Relics of Paladins Past, chapel entry - On unit enter - credit'),
(99880010, 12, 1, 0, 46, 0, 100, 0, 0, 33, 254057, 0, 7, 'Relics of Paladins Past, chapel door on the way out - On unit enter - credit'),
(99880011, 12, 0, 0, 46, 0, 100, 0, 0, 33, 253566, 0, 7, 'Relics of Paladins Past, on the way out of the Hall of Champions - On unit enter - credit'),
(99880012, 12, 0, 0, 46, 0, 100, 0, 0, 33, 241255, 0, 7, 'Relics of Paladins Past, back at Lord Maxwell Tyrosus - On unit enter - credit');

-- The dialogue: Lord Maxwell Tyrosus, Alonsus Faol and Arator.
DELETE FROM `conversation_template` WHERE `Id` IN (982921, 982923, 982925, 982924, 982926, 979837, 979835, 984675, 981027, 981028, 981029, 981030, 981031, 984833, 984783);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN (982921, 982923, 982925, 982924, 982926, 979837, 979835, 984675, 981027, 981028, 981029, 981030, 981031, 984833, 984783);
DELETE FROM `conversation_line_template` WHERE `Id` IN (82921, 82922, 82923, 82925, 82924, 82926, 79837, 79835, 79836, 84675, 84676, 84677, 81027, 81028, 81029, 81030, 81031, 84833, 84834, 84835, 84783);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(982921,82921,0,0,'',0),
(982923,82923,0,0,'',0),
(982925,82925,0,0,'',0),
(982924,82924,0,0,'',0),
(982926,82926,0,0,'',0),
(979837,79837,0,0,'',0),
(979835,79835,0,0,'',0),
(984675,84675,0,0,'',0),
(981027,81027,0,0,'',0),
(981028,81028,0,0,'',0),
(981029,81029,0,0,'',0),
(981030,81030,0,0,'',0),
(981031,81031,0,0,'',0),
(984833,84833,0,0,'',0),
(984783,84783,0,0,'',0);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(82921,0,0,0,0,0),
(82922,0,0,0,0,0),
(82923,0,0,0,0,0),
(82925,0,0,0,0,0),
(82924,0,0,0,0,0),
(82926,0,0,0,0,0),
(79837,0,0,0,0,0),
(79835,0,0,0,0,0),
(79836,0,1,0,0,0),
(84675,0,0,0,0,0),
(84676,0,0,0,0,0),
(84677,0,0,0,0,0),
(81027,0,0,0,0,0),
(81028,0,0,0,0,0),
(81029,0,0,0,0,0),
(81030,0,0,0,0,0),
(81031,0,0,0,0,0),
(84833,0,0,0,0,0),
(84834,0,0,0,0,0),
(84835,0,0,0,0,0),
(84783,0,0,0,0,0);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`) VALUES
(982921,0,0,0,237594,141883,0,0,0),
(982923,0,0,0,241255,124777,0,0,0),
(982925,0,0,0,241255,124777,0,0,0),
(982924,0,0,0,241255,124777,0,0,0),
(982926,0,0,0,241255,124777,0,0,0),
(979837,0,0,0,237594,141883,0,0,0),
(979835,0,0,0,237601,141282,0,0,0),
(979835,0,0,1,241255,124777,0,0,0),
(984675,0,0,0,241255,124777,0,0,0),
(981027,0,0,0,241255,124777,0,0,0),
(981028,0,0,0,241255,124777,0,0,0),
(981029,0,0,0,241255,124777,0,0,0),
(981030,0,0,0,241255,124777,0,0,0),
(981031,0,0,0,241255,124777,0,0,0),
(984833,0,0,0,241255,124777,0,0,0),
(984783,0,0,0,237601,141282,0,0,0);

-- Arator speaks after 5, 12 and 23 of the Scourge (objectives by creature label), at the chapel, at each relic and on the way out.
DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (462370, 462371, 462372, 461877, 458868, 458867, 458869, 458866, 458870, 465861, 459949);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`,`ConversationID`,`UpdatePhaseShift`,`UpdateZoneAuras`) VALUES
(462370,982923,0,0),
(462371,982925,0,0),
(462372,982924,0,0),
(461877,984675,0,0),
(458868,981029,0,0),
(458867,981028,0,0),
(458869,981030,0,0),
(458866,981027,0,0),
(458870,981031,0,0),
(465861,984833,0,0),
(459949,984783,0,0);
INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (86840), (86841);
UPDATE `quest_template_addon` SET `ScriptName` = 'SmartQuest' WHERE `ID` IN (86840, 86841);
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (86840, 86841) AND `source_type` = 5;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(86840, 5, 0, 0, 47, 0, 100, 0, 0, 143, 982921, 0, 7, 'Flickering Hope - On accepted - Create conversation'),
(86840, 5, 1, 0, 49, 0, 100, 0, 0, 143, 982926, 0, 7, 'Flickering Hope - On completion - Create conversation'),
(86840, 5, 2, 0, 50, 0, 100, 0, 0, 143, 979837, 0, 7, 'Flickering Hope - On rewarded - Create conversation'),
(86841, 5, 0, 0, 47, 0, 100, 0, 0, 143, 979835, 0, 7, 'Relics of Paladins Past - On accepted - Create conversation');

-- Alonsus Faol outside the chapel gives Scarlet Power (86842): he is its quest giver.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 237601;

-- The three quests are given one after another.
INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (86842);
UPDATE `quest_template_addon` SET `PrevQuestID` = 86840 WHERE `ID` = 86841;
UPDATE `quest_template_addon` SET `PrevQuestID` = 86841 WHERE `ID` = 86842;
