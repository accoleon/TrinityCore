-- A Shattered Past (66055), Obsidian Citadel: objective 429244 "Enter vaults beneath the Citadel" (creature 192998) is credited to a
-- player on the quest who comes to the vaults' entrance.
-- Estimates: the place (between the Zygor and RestedXP points for this objective) and the radius of 18 yd.

DELETE FROM `areatrigger` WHERE `SpawnId` = 99580620;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99580620, 99580620, 1, 2444, 2142, 2493.3, 172, 0, 1, '', 'Obsidian Citadel vaults, credit 192998 for 66055');

DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99580620 AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99580620, 1, 99580620, 1, 18, 18, 'SmartAreaTriggerAI');

DELETE FROM `areatrigger_template` WHERE `Id` = 99580620 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99580620, 1);

DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` = 99580620;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(99580620, 12, 0, 0, 46, 0, 0, 33, 192998, 0, 7, 'Obsidian Citadel vaults - On enter - Credit 192998');
