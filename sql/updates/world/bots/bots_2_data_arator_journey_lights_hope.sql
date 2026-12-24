-- Flickering Hope (86840) and Relics of Paladins Past (86841): the Scourge around Light's Hope Chapel, the five relics of the
-- Sanctum of Light and the dialogue of both quests. The order of the lines is that of retail videos of the two quests; the texts and
-- their chains are the client's ConversationLine rows. A conversation id is the id of its first line + 900000: the client data
-- holds no conversation ids for these lines.
-- The Scourge exists only for a player whose quest is not complete yet. The phase is a cosmetic one of the client data, so the
-- player goes on seeing the unphased world; which phase retail uses is not known (estimate).
-- Level band, faction, spawn points, respawn and wander distance are estimates: the points lie inside the quest's map area, around the
-- places the guides send the player to, away from Lord Maxwell Tyrosus, on the navmesh floor.
-- A Scourge Remnant fills the bar by its own 3 percent only: in a retail video a kill moves the bar from 5 to 8. A kill credit for the
-- Ravaging Abomination's entry on top fills the bar before the last hidden count of 23 kills, and the quest stays incomplete.
-- The relics. Each is a chest with personal loot; the loot holds its relic. Places are the guides' coordinates; the height is
-- that of the floor. Retail lays each relic on a stone table, which is not spawned: its model is not known.
-- Credits of 86841 by place: into the chapel, out of the Hall of Champions, out through the chapel door, back at Lord Maxwell
-- Tyrosus. The door's second credit is a sequenced objective: it counts only once the relics are held, and the credit at Tyrosus
-- is sequenced after it. In a retail video the chapel credit comes inside the chapel, near 2302 -5337, not at its door; the radii
-- are estimates.
-- The dialogue: Lord Maxwell Tyrosus, Alonsus Faol and Arator.
-- Arator speaks after 5, 12 and 23 of the Scourge (objectives by creature label), at the chapel, at each relic and on the way out.
-- Alonsus Faol outside the chapel gives Scarlet Power (86842): he is its quest giver.
-- The three quests are given one after another.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99880010, 99880011, 99880012);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99880010, 99880010, 1, 0, 2298, -5336, 90.09, 0, 'SmartAreaTriggerAI', 'Relics of Paladins Past - chapel entry'),
(99880011, 99880011, 1, 0, 2432, -5416, 49.26, 0, 'SmartAreaTriggerAI', 'Relics of Paladins Past - on the way out of the Hall of Champions'),
(99880012, 99880012, 1, 0, 2260.7, -5259.3, 80.01, 0, 'SmartAreaTriggerAI', 'Relics of Paladins Past - back at Lord Maxwell Tyrosus');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99880010, 99880011, 99880012);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99880010, 1, 99880010, 1, 8, 8, 'SmartAreaTriggerAI'),
(99880011, 1, 99880011, 1, 14, 14, 'SmartAreaTriggerAI'),
(99880012, 1, 99880012, 1, 12, 12, 'SmartAreaTriggerAI');

DELETE FROM `areatrigger_template` WHERE `Id` IN (99880010, 99880011, 99880012);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99880010, 1),
(99880011, 1),
(99880012, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=26903 AND `SourceEntry`=139;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(26, 26903, 139, 0, 0, 47, 0, 86840, 8, 0, '', 'Apply Phase 26903 if quest 86840 is in progress');

DELETE FROM `conversation_actors` WHERE `ConversationId` IN (979835, 979837, 981027, 981028, 981029, 981030, 981031, 982921, 982923, 982924, 982925, 982926, 984675, 984783, 984833);
INSERT INTO `conversation_actors` (`ConversationId`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`) VALUES
(979835, 0, 237601, 141282),
(979835, 1, 241255, 124777),
(979837, 0, 237594, 141883),
(981027, 0, 241255, 124777),
(981028, 0, 241255, 124777),
(981029, 0, 241255, 124777),
(981030, 0, 241255, 124777),
(981031, 0, 241255, 124777),
(982921, 0, 237594, 141883),
(982923, 0, 241255, 124777),
(982924, 0, 241255, 124777),
(982925, 0, 241255, 124777),
(982926, 0, 241255, 124777),
(984675, 0, 241255, 124777),
(984783, 0, 237601, 141282),
(984833, 0, 241255, 124777);

DELETE FROM `conversation_line_template` WHERE `Id` IN (79835, 79836, 79837, 81027, 81028, 81029, 81030, 81031, 82921, 82922, 82923, 82924, 82925, 82926, 84675, 84676, 84677, 84783, 84833, 84834, 84835);
INSERT INTO `conversation_line_template` (`Id`, `ActorIdx`) VALUES
(79835, 0),
(79836, 1),
(79837, 0),
(81027, 0),
(81028, 0),
(81029, 0),
(81030, 0),
(81031, 0),
(82921, 0),
(82922, 0),
(82923, 0),
(82924, 0),
(82925, 0),
(82926, 0),
(84675, 0),
(84676, 0),
(84677, 0),
(84783, 0),
(84833, 0),
(84834, 0),
(84835, 0);

DELETE FROM `conversation_template` WHERE `Id` IN (979835, 979837, 981027, 981028, 981029, 981030, 981031, 982921, 982923, 982924, 982925, 982926, 984675, 984783, 984833);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`) VALUES
(979835, 79835),
(979837, 79837),
(981027, 81027),
(981028, 81028),
(981029, 81029),
(981030, 81030),
(981031, 81031),
(982921, 82921),
(982923, 82923),
(982924, 82924),
(982925, 82925),
(982926, 82926),
(984675, 84675),
(984783, 84783),
(984833, 84833);

DELETE FROM `creature` WHERE `guid` IN (99402070, 99402071, 99402072, 99402073, 99402074, 99402075, 99402076, 99402077, 99402078, 99402079, 99402080, 99402081, 99402082, 99402083, 99402084, 99402085, 99402086, 99402087, 99402088, 99402089, 99402090, 99402091, 99402092, 99402093, 99402094, 99402095, 99402096, 99402097, 99402098, 99402099);
INSERT INTO `creature` (`guid`, `id`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99402070, 237731, 26903, 2200.22, -5299.52, 87.5, 4.09, 20, 5, 1),
(99402071, 237739, 26903, 2205.06, -5309.03, 88.4, 1.4, 20, 5, 1),
(99402072, 237739, 26903, 2189.37, -5318.19, 92.95, 3.62, 20, 5, 1),
(99402073, 237739, 26903, 2187.1, -5292.63, 87.52, 0.29, 20, 5, 1),
(99402074, 237739, 26903, 2196.65, -5288.75, 87.11, 1.13, 20, 5, 1),
(99402075, 237731, 26903, 2142.91, -5239.78, 76.29, 2.34, 20, 5, 1),
(99402076, 237731, 26903, 2151.11, -5234.2, 76.76, 0.37, 20, 5, 1),
(99402077, 237739, 26903, 2158.99, -5218.99, 77.76, 2.69, 20, 5, 1),
(99402078, 237739, 26903, 2149.93, -5221.08, 77.47, 2.85, 20, 5, 1),
(99402079, 237739, 26903, 2165.87, -5243.91, 80.84, 1.81, 20, 5, 1),
(99402080, 237731, 26903, 2391.97, -5189.64, 74.55, 2.63, 20, 5, 1),
(99402081, 237739, 26903, 2383.34, -5188.74, 75.08, 4.2, 20, 5, 1),
(99402082, 237739, 26903, 2388.13, -5201.69, 74.12, 5.5, 20, 5, 1),
(99402083, 237739, 26903, 2381.24, -5175.35, 75.29, 3.73, 20, 5, 1),
(99402084, 237739, 26903, 2397.17, -5205.12, 75.4, 2.98, 20, 5, 1),
(99402085, 237731, 26903, 2379.92, -5243.45, 78.64, 4.41, 20, 5, 1),
(99402086, 237731, 26903, 2369.99, -5255.85, 80.9, 5.16, 20, 5, 1),
(99402087, 237739, 26903, 2370.29, -5236.11, 81.07, 5.55, 20, 5, 1),
(99402088, 237739, 26903, 2380.22, -5230.1, 78.09, 2.25, 20, 5, 1),
(99402089, 237739, 26903, 2399.25, -5233.92, 78.09, 4.9, 20, 5, 1),
(99402090, 237731, 26903, 2233.64, -5176.78, 75.16, 2.46, 20, 5, 1),
(99402091, 237739, 26903, 2218.17, -5162.17, 74.53, 3.98, 20, 5, 1),
(99402092, 237739, 26903, 2225.83, -5163.42, 74.83, 1.31, 20, 5, 1),
(99402093, 237739, 26903, 2234.5, -5152.85, 74.08, 6.24, 20, 5, 1),
(99402094, 237739, 26903, 2211.03, -5162.6, 72.95, 0.54, 20, 5, 1),
(99402095, 237731, 26903, 2307.07, -5159.72, 71.16, 1.66, 20, 5, 1),
(99402096, 237731, 26903, 2302.72, -5170.06, 71.16, 0.15, 20, 5, 1),
(99402097, 237739, 26903, 2311.41, -5168.67, 71.16, 0.92, 20, 5, 1),
(99402098, 237739, 26903, 2296.67, -5165.92, 71.16, 3.32, 20, 5, 1),
(99402099, 237739, 26903, 2302.84, -5148.45, 71.16, 6.19, 20, 5, 1);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry`=237601;
UPDATE `creature_template` SET `faction`=21 WHERE `entry` IN (237731, 237739);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (237731, 237739);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`) VALUES
(237731, 0, 2718, 11, 2, 316671),
(237739, 0, 2718, 11, 1, 316679);

DELETE FROM `gameobject` WHERE `guid` IN (99475570, 99475571, 99475572, 99475573, 99475574);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475570, 508705, 2483.4, -5421.2, 47.05, 1, 10, 255, 1),
(99475571, 523388, 2441, -5464.9, 47.05, 1, 10, 255, 1),
(99475572, 523389, 2469.3, -5491.1, 47.05, 1, 10, 255, 1),
(99475573, 523390, 2495.8, -5502.4, 51.66, 1, 10, 255, 1),
(99475574, 523391, 2523.3, -5473.6, 51.66, 1, 10, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (131690, 131704, 131705, 131706, 131707);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`) VALUES
(131690, 0, 237518, 1),
(131704, 0, 237519, 1),
(131705, 0, 237573, 1),
(131706, 0, 237574, 1),
(131707, 0, 237513, 1);

DELETE FROM `phase_area` WHERE `AreaId`=139;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(139, 26903, 'Cosmetic: See the Scourge at Light\'s Hope Chapel: Flickering Hope 86840 in progress');

DELETE FROM `phase_name` WHERE `ID`=26903;
INSERT INTO `phase_name` (`ID`, `Name`) VALUES
(26903, 'Cosmetic: See the Scourge at Light\'s Hope Chapel');

DELETE FROM `quest_objectives_completion_effect` WHERE `ObjectiveID` IN (458866, 458867, 458868, 458869, 458870, 459949, 461877, 462370, 462371, 462372, 465861);
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `ConversationID`) VALUES
(458866, 981027),
(458867, 981028),
(458868, 981029),
(458869, 981030),
(458870, 981031),
(459949, 984783),
(461877, 984675),
(462370, 982923),
(462371, 982925),
(462372, 982924),
(465861, 984833);

DELETE FROM `quest_template_addon` WHERE `ID` IN (86840, 86841, 86842);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ScriptName`) VALUES
(86840, 0, 'SmartQuest'),
(86841, 86840, 'SmartQuest'),
(86842, 86841, 'SmartQuest');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((86840, 5), (86841, 5), (99880010, 12), (99880011, 12), (99880012, 12));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(86840, 5, 0, 0, 47, 143, 982921, 7, 'Flickering Hope - On accepted - Create conversation'),
(86840, 5, 1, 0, 49, 143, 982926, 7, 'Flickering Hope - On completion - Create conversation'),
(86840, 5, 2, 0, 50, 143, 979837, 7, 'Flickering Hope - On rewarded - Create conversation'),
(86841, 5, 0, 0, 47, 143, 979835, 7, 'Relics of Paladins Past - On accepted - Create conversation'),
(99880010, 12, 0, 0, 46, 33, 246279, 7, 'Relics of Paladins Past, chapel entry - On unit enter - credit'),
(99880010, 12, 1, 0, 46, 33, 254057, 7, 'Relics of Paladins Past, chapel door on the way out - On unit enter - credit'),
(99880011, 12, 0, 0, 46, 33, 253566, 7, 'Relics of Paladins Past, on the way out of the Hall of Champions - On unit enter - credit'),
(99880012, 12, 0, 0, 46, 33, 241255, 7, 'Relics of Paladins Past, back at Lord Maxwell Tyrosus - On unit enter - credit');
