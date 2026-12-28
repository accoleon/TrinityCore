-- Sunscale Behemoth (69837): a bonus objective (QuestType 3, auto-accept and auto-complete, no quest giver or ender). Its area
-- gives the quest and the death of the rare Sunscale Behemoth 193133 completes it.
-- The area: 60 yd around the creature, an estimate (no POI polygon in the data).
-- The spawn is RestedXP's point (63.5, 48.6 of UiMap 2023), z from the terrain. Faction, content tuning (2469, its own row of
-- difficulty 1) and the 120 s respawn are those of the other rares of the zone; health and damage stay the template's.

DELETE FROM `areatrigger` WHERE `SpawnId`=99577000;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99577000, 99577000, 1, 2444, -1033.9, 2013.7, 335.4, 0, 1, 'at_task_quest_area', 'Ohn\'ahran Plains - adds Sunscale Behemoth 69837');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99577000;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`) VALUES
(99577000, 1, 99577000, 1, 0, 60, 60);

DELETE FROM `areatrigger_task_quest` WHERE `AreaTriggerId`=99577000;
INSERT INTO `areatrigger_task_quest` (`AreaTriggerId`, `IsCustom`, `QuestId`, `Comment`) VALUES
(99577000, 1, 69837, 'Sunscale Behemoth - Ohn\'ahran Plains');

DELETE FROM `areatrigger_template` WHERE `Id`=99577000;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetFlags`) VALUES
(99577000, 1, 1, 24);

DELETE FROM `creature` WHERE `guid`=99577000;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99577000, 193133, 2444, 13645, 0, -1033.9, 2013.7, 335.49, 1.6, 120, 5, 1);

UPDATE `creature_template` SET `faction`=14 WHERE `entry`=193133;

UPDATE `creature_template_difficulty` SET `ContentTuningID`=2469 WHERE `Entry`=193133 AND `DifficultyID`=0;

-- Shattering Bite: 2 s cast, 12 s cooldown.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=193133;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=193133;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(193133, 0, 0, 0, 0, 4000, 7000, 12000, 15000, 11, 396613, 2, 'Sunscale Behemoth - In combat - Cast Shattering Bite');
