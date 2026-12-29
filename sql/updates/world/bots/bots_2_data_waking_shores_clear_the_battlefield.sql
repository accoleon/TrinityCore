-- Clear the Battlefield (66117), The Waking Shores: a bonus objective (QuestType 3, a progress bar, no quest giver). Its area, the
-- polygon of quest_poi_points, gives the quest, and the creatures already spawned there fill the bar.
-- Estimates: the polygon is covered by cylinders of 120 yd radius from z 40 to z 340, because an area works only while its own part
-- of the map is loaded.

DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99580600 AND 99580619;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99580600, 99580600, 1, 2444, 900, 100, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580601, 99580600, 1, 2444, 900, 250, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580602, 99580600, 1, 2444, 900, 400, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580603, 99580600, 1, 2444, 1050, -50, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580604, 99580600, 1, 2444, 1050, 100, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580605, 99580600, 1, 2444, 1050, 250, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580606, 99580600, 1, 2444, 1050, 400, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580607, 99580600, 1, 2444, 1200, -200, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580608, 99580600, 1, 2444, 1200, -50, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580609, 99580600, 1, 2444, 1200, 100, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580610, 99580600, 1, 2444, 1200, 250, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117'),
(99580611, 99580600, 1, 2444, 1350, -50, 40, 0, 1, 'at_task_quest_area', 'adds Clear the Battlefield 66117');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99580600 AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`) VALUES
(99580600, 1, 99580600, 1, 4, 120, 120, 300, 300);

DELETE FROM `areatrigger_task_quest` WHERE `AreaTriggerId`=99580600 AND `IsCustom`=1;
INSERT INTO `areatrigger_task_quest` (`AreaTriggerId`, `IsCustom`, `QuestId`, `Comment`) VALUES
(99580600, 1, 66117, 'Clear the Battlefield');

DELETE FROM `areatrigger_template` WHERE `Id`=99580600 AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetFlags`) VALUES
(99580600, 1, 1, 24);
