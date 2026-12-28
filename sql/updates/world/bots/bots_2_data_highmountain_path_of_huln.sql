-- The Path of Huln (39575): the escort of Spiritwalker Ebonhorn (96164) ends on the road before the cave (the quest guides'
-- point; a second trigger covers the cave's mouth, where he stands), and the jump ends in the pool of the Vault, beside
-- Wrathion (96273). Server areatriggers give the credits. The escort itself is not scripted. The radii are a reconstruction.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99571110, 99571111, 99571112);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99571110, 99571110, 1, 1220, 3547.4, 4512.8, 815.6, 0, 1, 'SmartAreaTriggerAI', 'The Path of Huln (39575) - Escort Spiritwalker Ebonhorn to the Path of Huln'),
(99571112, 99571112, 1, 1220, 3533.7, 4596.1, 814.3, 0, 1, 'SmartAreaTriggerAI', 'The Path of Huln (39575) - Escort Spiritwalker Ebonhorn to the Path of Huln (road)'),
(99571111, 99571111, 1, 1220, 3630, 4372, 664, 0, 1, 'SmartAreaTriggerAI', 'The Path of Huln (39575) - Jump in to the Vault');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99571110, 99571111, 99571112);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99571110, 1, 99571110, 1, 20, 20),
(99571111, 1, 99571111, 1, 50, 50),
(99571112, 1, 99571112, 1, 20, 20);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99571110, 99571111, 99571112);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99571110, 1),
(99571111, 1),
(99571112, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99571110, 99571111, 99571112);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(99571110, 12, 0, 0, 46, 0, 33, 96164, 0, 7, 'The Path of Huln (39575) - Escort Spiritwalker Ebonhorn to the Path of Huln'),
(99571111, 12, 0, 0, 46, 0, 33, 96273, 0, 7, 'The Path of Huln (39575) - Jump in to the Vault'),
(99571112, 12, 0, 0, 46, 0, 33, 96164, 0, 7, 'The Path of Huln (39575) - Escort Spiritwalker Ebonhorn to the Path of Huln (road)');
