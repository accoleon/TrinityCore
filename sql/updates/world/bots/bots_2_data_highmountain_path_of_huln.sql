-- The Path of Huln (39575): the escort of Spiritwalker Ebonhorn (96164) ends at the cave's mouth where he stands, and the
-- jump ends in the pool of the Vault, beside Wrathion (96273). A server areatrigger at each place gives the credit. The
-- escort itself is not scripted. The places are the quest guides' points, the radii a reconstruction.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99571110, 99571111);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99571110, 99571110, 1, 1220, 3547.4, 4512.8, 815.6, 0, 1, 'SmartAreaTriggerAI', 'The Path of Huln (39575) - Escort Spiritwalker Ebonhorn to the Path of Huln'),
(99571111, 99571111, 1, 1220, 3614.7, 4401.4, 662, 0, 1, 'SmartAreaTriggerAI', 'The Path of Huln (39575) - Jump in to the Vault');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99571110, 99571111);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99571110, 1, 99571110, 1, 20, 20),
(99571111, 1, 99571111, 1, 40, 40);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99571110, 99571111);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99571110, 1),
(99571111, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99571110, 99571111);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(99571110, 12, 0, 0, 46, 0, 33, 96164, 0, 7, 'The Path of Huln (39575) - Escort Spiritwalker Ebonhorn to the Path of Huln'),
(99571111, 12, 0, 0, 46, 0, 33, 96273, 0, 7, 'The Path of Huln (39575) - Jump in to the Vault');
