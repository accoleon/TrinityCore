-- Prey: Anguish from Beyond (96528) in the Crypt of the Lost Warrior (area 16996, UiMap 2641, on map 0): the relics, the Revenant
-- Prey, the Servants of Ral'kala, Ral'kala's lines and the Escape Rope. Counts, lines and places are read from three retail videos;
-- a value marked "estimate" has no source. The entrance is open: the crypt is part of the isle.
-- Sanctum Attendant Ethrandil stands on the threshold of the crypt, not on the hill above it (video)
-- Creatures: level of the isle, 1 gold 70 silver to 2 gold 10 silver each (video: 1 gold 70 silver from one kill)
-- The chance of a line and the spell timers are estimates. The Revenants' cast "Smash" is missing: no spell of that name has a cast time.
-- "video" is a place where the video's player fought, from its map coordinates; "estimate" fills the hall the route guide names
-- (56.12,49.75), which the videos pass by. Respawn after 60 s is an estimate.
-- video
-- estimate
-- Potent Ossified Relic: clickable on the quest, gone for the player who used it. Display (that of the isle's relics) and lock are stand-ins.
-- The quest's two hidden area objectives: Ral'kala speaks where each player first enters. Places from the video, radii estimates.
-- Ral'kala's lines (broadcast_text 312311, 312320, 312313). Retail's conversation ids are unknown: private ids.
-- Escape Rope: 1295294 shows the button in the crypt while the quest is complete and not turned in; it returns to the entrance stairs.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (9137801, 9137802);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `Comment`) VALUES
(9137801, 9137801, 1, 0, 6826.37, -11941.58, 128.97, 0, 'Crypt of the Lost Warrior - first room of the revenants'),
(9137802, 9137802, 1, 0, 6960.55, -11874.77, 94.01, 0, 'Crypt of the Lost Warrior - burial hall');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (9137801, 9137802);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(9137801, 1, 42918, 0, 8, 8),
(9137802, 1, 42920, 0, 14, 14);

DELETE FROM `areatrigger_template` WHERE `Id` IN (42918, 42920);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(42918, 0),
(42920, 0);

DELETE FROM `conversation_actors` WHERE `ConversationId` IN (9213781, 9213782, 9213783);
INSERT INTO `conversation_actors` (`ConversationId`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`) VALUES
(9213781, 0, 258928, 141198),
(9213782, 0, 258928, 141198),
(9213783, 0, 258928, 141198);

DELETE FROM `conversation_line_template` WHERE `Id` IN (93825, 93826, 93827);
INSERT INTO `conversation_line_template` (`Id`) VALUES
(93825),
(93826),
(93827);

DELETE FROM `conversation_template` WHERE `Id` IN (9213781, 9213782, 9213783);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`) VALUES
(9213781, 93826),
(9213782, 93827),
(9213783, 93825);

DELETE FROM `creature` WHERE `guid` IN (99483001, 99842101, 99842102, 99842103, 99842104, 99842105, 99842106, 99842107, 99842108, 99842109, 99842110, 99842111, 99842112, 99842113, 99842114, 99842115, 99842116, 99842121, 99842122, 99842123, 99842124);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99483001, 265529, 6784.25, -11974, 129.66, 3.69712, 300, 0, 0),
(99842101, 265515, 6827.47, -11987.65, 129.49, 0, 60, 3, 1),
(99842102, 265515, 6824.98, -11943.25, 128.97, 1.4, 60, 3, 1),
(99842103, 265515, 6820.28, -11916.68, 129.03, 2.8, 60, 3, 1),
(99842104, 265515, 6825.81, -11918.34, 129.03, 4.2, 60, 3, 1),
(99842105, 265515, 6852.37, -11922.08, 129.17, 5.6, 60, 3, 1),
(99842106, 265515, 6855.14, -11915.44, 129.17, 0.72, 60, 3, 1),
(99842107, 265515, 6863.99, -11911.29, 121.09, 2.12, 60, 3, 1),
(99842108, 265515, 6942.57, -11916.68, 98.79, 3.52, 60, 3, 1),
(99842109, 265515, 6960.27, -11915.44, 95.45, 4.92, 60, 3, 1),
(99842110, 265515, 6958.34, -11920.83, 95.46, 0.04, 60, 3, 1),
(99842111, 265515, 6966.91, -11885.15, 93.97, 1.44, 60, 3, 1),
(99842112, 265515, 6955.29, -11882.24, 93.97, 2.84, 60, 3, 1),
(99842113, 265515, 6949.48, -11869.38, 93.97, 4.24, 60, 3, 1),
(99842114, 265515, 6972.17, -11861.08, 93.97, 5.64, 60, 3, 1),
(99842115, 265515, 6898.3, -11846.55, 94, 0.76, 60, 0, 0),
(99842116, 265515, 6884.47, -11836.17, 94, 2.16, 60, 0, 0),
(99842121, 265566, 6867.87, -11918.76, 121.09, 0, 60, 0, 0),
(99842122, 265566, 6932.88, -11917.6, 101.94, 1.4, 60, 0, 0),
(99842123, 265566, 6961.93, -11873.11, 94.01, 2.8, 60, 0, 0),
(99842124, 265566, 6890.69, -11842.9, 94, 4.2, 60, 0, 0);

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry` IN (265515, 265566);

DELETE FROM `creature_template_addon` WHERE `entry`=265515;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(265515, '1295172');

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (265515, 265566);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `GoldMin`, `GoldMax`) VALUES
(265515, 0, 5381, 11, 1, 349027, 17000, 21000),
(265566, 0, 5381, 11, 2, 349078, 17000, 21000);

DELETE FROM `creature_text` WHERE `CreatureID` IN (265515, 265529, 265566);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(265515, 0, 0, 'So cold...', 12, 100, 0, 'Revenant Prey - aggro'),
(265515, 0, 1, 'You... again?', 12, 100, 0, 'Revenant Prey - aggro'),
(265515, 0, 2, 'Astalor!', 12, 100, 0, 'Revenant Prey - aggro'),
(265515, 0, 3, 'Not this time!', 12, 100, 0, 'Revenant Prey - aggro'),
(265515, 0, 4, 'Crystal... burns!', 12, 100, 0, 'Revenant Prey - aggro'),
(265529, 0, 0, 'Your crystal... These ruins. I wonder if Magister Astalor knew this would happen?', 12, 100, 315188, 'Sanctum Attendant Ethrandil - 96528 accepted'),
(265566, 0, 0, 'Your master is unwelcome here.', 12, 100, 0, 'Servant of Ral\'kala - aggro'),
(265566, 0, 1, 'You spit at death...', 12, 100, 0, 'Servant of Ral\'kala - aggro');

DELETE FROM `gameobject` WHERE `guid` IN (99842101, 99842102, 99842103, 99842104, 99842105, 99842106, 99842107, 99842108, 99842109, 99842110, 99842111, 99842112, 99842113, 99842114, 99842115, 99842116, 99842117, 99842118, 99842119, 99842120, 99842121, 99842122);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99842101, 653484, 6797.29, -11974.62, 129.48, 1, 60, 255, 1),
(99842102, 653484, 6832.51, -11984.29, 129.64, 1, 60, 255, 1),
(99842103, 653484, 6816.71, -11999.81, 129.63, 1, 60, 255, 1),
(99842104, 653484, 6824.1, -11960.59, 129.65, 1, 60, 255, 1),
(99842105, 653484, 6819.7, -11952.29, 128.97, 1, 60, 255, 1),
(99842106, 653484, 6832.29, -11945.32, 128.97, 1, 60, 255, 1),
(99842107, 653484, 6818.09, -11913.49, 128.98, 1, 60, 255, 1),
(99842108, 653484, 6834, -11918.88, 129.04, 1, 60, 255, 1),
(99842109, 653484, 6852.01, -11919.71, 129.17, 1, 60, 255, 1),
(99842110, 653484, 6851.79, -11903.11, 129.17, 1, 60, 255, 1),
(99842111, 653484, 6859.79, -11922.29, 121.09, 1, 60, 255, 1),
(99842112, 653484, 6875.09, -11924.9, 121.09, 1, 60, 255, 1),
(99842113, 653484, 6870.61, -11931.5, 122.11, 1, 60, 255, 1),
(99842114, 653484, 6954.6, -11923.62, 95.5, 1, 60, 255, 1),
(99842115, 653484, 6966.3, -11920.71, 95.4, 1, 60, 255, 1),
(99842116, 653484, 6978.01, -11876.6, 95.35, 1, 60, 255, 1),
(99842117, 653484, 6941.71, -11879.29, 95.55, 1, 60, 255, 1),
(99842118, 653484, 6920.21, -11890.29, 95.44, 1, 60, 255, 1),
(99842119, 653484, 6980.69, -11864.52, 95.43, 1, 60, 255, 1),
(99842120, 653484, 6902.17, -11853.19, 93.97, 1, 60, 255, 1),
(99842121, 653484, 6878.93, -11829.95, 93.97, 1, 60, 255, 1),
(99842122, 653484, 6890, -11800.9, 95.53, 1, 60, 255, 1);

DELETE FROM `gameobject_template` WHERE `entry`=653484;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `Data0`, `Data1`, `Data5`, `Data20`) VALUES
(653484, 10, 39278, 'Potent Ossified Relic', 43, 96528, 1, 1);

DELETE FROM `quest_template_addon` WHERE `ID`=96528;
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ScriptName`) VALUES
(96528, 96532, 'quest_prey_anguish_from_beyond');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (265515, 265566);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(265515, 0, 0, 0, 4, 40, 0, 0, 0, 0, 1, 0, 0, 7, 'Revenant Prey - On Aggro - Say Line 0'),
(265566, 0, 0, 0, 4, 60, 0, 0, 0, 0, 1, 0, 0, 7, 'Servant of Ral\'kala - On Aggro - Say Line 0'),
(265566, 0, 1, 0, 0, 100, 0, 500, 3000, 3500, 11, 198407, 64, 2, 'Servant of Ral\'kala - In Combat - Cast Necrotic Bolt'),
(265566, 0, 2, 0, 0, 100, 3000, 4000, 14000, 17000, 11, 1258667, 0, 2, 'Servant of Ral\'kala - In Combat - Cast Deathly Decay');

DELETE FROM `spell_area` WHERE `spell`=1295294;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `aura_spell`, `racemask`, `gender`, `quest_start_status`, `quest_end_status`) VALUES
(1295294, 16996, 96528, 0, 0, 2, 2, 0);

DELETE FROM `spell_target_position` WHERE `ID`=1295291;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(1295291, 0, 0, 6793.5, -11981.01, 129.48);
