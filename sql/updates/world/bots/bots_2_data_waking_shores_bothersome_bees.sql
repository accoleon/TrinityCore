-- Quest 66734, the release of the bees: at the lake the guides and the quest's map point name, a player with all eight bees
-- bagged gets the client's extra action button (aura 374671, override spell 374670 Bee Free!), whose own effect credits
-- 190764; leaving the shore or finishing the quest takes it away. The bagging of the bees is a click on them, in the SmartAI rows of 190543.
-- The trigger's radius is a reconstruction.
-- The credit entries 193624 and 190764 have no template in the data; without one a kill credit is refused. Their names are chosen.

DELETE FROM `creature_template` WHERE `entry` IN (193624, 190764);
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `speed_walk`, `speed_run`, `unit_class`, `type`) VALUES
(193624, 'Kill Credit: Bothersome Bee Bagged', 35, 1, 1.14286, 1, 10),
(190764, 'Kill Credit: Bothersome Bees Released', 35, 1, 1.14286, 1, 10);

DELETE FROM `creature_template_model` WHERE `CreatureID` IN (193624, 190764);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(193624, 0, 11686, 1, 1),
(190764, 0, 11686, 1, 1);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=190811;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=190811;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(190811, 0, 0, 0, 54, 0, 0, 33, 190764, 0, 0, 7, 0, 'Released bee - On summoned by Bee Free! 374670 - credit 190764 to the summoner, as the spell does');

DELETE FROM `areatrigger_template` WHERE `IsCustom`=1 AND `Id` IN (99876151);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99876151, 1);

DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=1 AND `Id` IN (99876151);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Shape`, `ShapeData0`, `ShapeData1`) VALUES
(99876151, 1, 99876151, 1, 0, 25, 25);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99876151);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99876151, 99876151, 1, 2444, '0', 1618, 110, 125, 0, 'SmartAreaTriggerAI', 'Lake shore, release of the bees (66734)');

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99876151);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(99876151, 12, 0, 0, 46, 0, 0, 85, 374671, 2, 0, 7, 0, 'Lake shore, release of the bees (66734)'),
(99876151, 12, 1, 0, 88, 0, 0, 28, 374671, 0, 0, 7, 0, 'Lake shore, release of the bees (66734)');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=12 AND `SourceEntry` IN (99876151);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99876151, 12, 0, 47, 0, 66734, 8, 0, '', 'quest 66734 incomplete'),
(22, 1, 99876151, 12, 0, 48, 0, 427993, 0, 8, '', 'eight bees bagged'),
(22, 1, 99876151, 12, 0, 48, 0, 427994, 0, 0, '', 'bees not released');
