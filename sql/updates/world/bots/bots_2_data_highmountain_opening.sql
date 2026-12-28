-- The first quests of Highmountain.
-- 38907: Warbrave Oro stands at Riverbend's road as a second starter, and at Thunder Totem (106244) as the arrival credit;
-- a server areatrigger gives it at the lower entrance, where the way to Mayla Highmountain leads in.
-- 39572: Moozy Waterwise (95130) starts it.
-- 39614: a click kicks a stranded Whitewater Carp (95148) into the river. 39277: the Bug Sprayer's spray (188465) reaches the
-- Drogbar of the river camps, whose scripts give the credit once per aura. Radii and respawn times are a reconstruction.

DELETE FROM `creature` WHERE `guid` IN (99572010, 99572011);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99572010, 97666, 1220, '0', 3864, 5146, 645.7, 0.8, 300),
(99572011, 106244, 1220, '0', 4148, 4373, 768.1, 3.3, 300);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99572004);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99572004, 99572004, 1, 1220, 4047.5, 4475.9, 663.3, 0, 1, 'SmartAreaTriggerAI', 'Keepers of the Hammer (38907) - Meet Warbrave Oro at Thunder Totem (lower entrance)');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99572004);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99572004, 1, 99572004, 1, 15, 15);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99572004);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99572004, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99572004);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(99572004, 12, 0, 0, 46, 0, 0, 0, 0, 0, 33, 106244, 0, 7, 0, 0, 'Keepers of the Hammer (38907) - Meet Warbrave Oro at Thunder Totem (lower entrance)');

DELETE FROM `creature_queststarter` WHERE `quest`=39572;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(95130, 39572);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (95013, 96124, 106244);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=95148;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=188465;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(13, 1, 188465, 0, 0, 31, 0, 3, 95013, 0, 'Bug Sprayer targets Drogbar Wormhook'),
(13, 1, 188465, 0, 1, 31, 0, 3, 96124, 0, 'Bug Sprayer targets Drogbar Rivertroller');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (95013, 95148, 96124, 106244);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(106244, 0, 0, 0, 10, 1, 20, 0, 0, 1, 33, 106244, 0, 7, 0, 0, 'Player in line of sight (20 yd) - Quest credit: Meet Warbrave Oro at Thunder Totem'),
(95148, 0, 0, 1, 64, 0, 0, 0, 0, 0, 33, 95148, 0, 7, 0, 0, 'Whitewater Carp - On click - Quest credit: carp returned to the river'),
(95148, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 500, 30, 1, 0, 0, 'Whitewater Carp - Linked - Despawn for 30 s'),
(95013, 0, 0, 0, 8, 188465, 0, 60000, 60000, 0, 33, 95017, 0, 7, 0, 0, 'Drogbar Wormhook - On hit by the Bug Sprayer - Quest credit: Drogbar sprayed'),
(96124, 0, 0, 0, 8, 188465, 0, 60000, 60000, 0, 33, 95017, 0, 7, 0, 0, 'Drogbar Rivertroller - On hit by the Bug Sprayer - Quest credit: Drogbar sprayed');
