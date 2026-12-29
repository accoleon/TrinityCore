-- The Perfect Horse, of Course (48903): Majo leads the player to the stables, four horses are inspected by a click, and Majo asks for
-- help to mount. The clicks and their spells are the client's; Majo's walk is given as an arrival at the stables.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` IN (128476, 128478, 124847, 127618);
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (128476, 128478, 124847, 127618);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(128476, 254965, 1),
(128478, 254961, 1),
(124847, 254964, 1),
(127618, 254969, 1);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (128476, 128478, 124847, 127618);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(18, 128476, 254965, 47, 48903, 8, 'Goldie - Inspecting if The Perfect Horse, of Course is in progress'),
(18, 128478, 254961, 47, 48903, 8, 'Scout - Inspecting if The Perfect Horse, of Course is in progress'),
(18, 124847, 254964, 47, 48903, 8, 'Avalon - Inspecting if The Perfect Horse, of Course is in progress'),
(18, 127618, 254969, 47, 48903, 8, 'Maxwell - Inspecting if The Perfect Horse, of Course is in progress');

-- The stables. The centre and radius are estimates: the first horse and the place Majo stops at are inside, the quest's giver is not.
DELETE FROM `areatrigger` WHERE `SpawnId` = 99402311;
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99402311 AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` = 99402311 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99402311, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(99402311, 1, 99402311, 1, 0, -1, 0, 13, 13, 'SmartAreaTriggerAI');
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99402311, 99402311, 1, 1643, '0', 1033, 1157, 39.2, 0, 1, 'SmartAreaTriggerAI', 'The Perfect Horse, of Course - the stables');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 99402311 AND `SourceId` = 12;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(22, 1, 99402311, 12, 47, 48903, 8, 'Stables credit if The Perfect Horse, of Course is in progress');

-- Majo (127492): greeting Majo after the last horse helps them mount.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 127492;
DELETE FROM `smart_scripts` WHERE (`entryorguid` = 99402311 AND `source_type` = 12) OR (`entryorguid` = 127492 AND `source_type` = 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(99402311, 12, 0, 0, 46, 33, 127637, 7, 'The stables - On unit enter - Credit following Majo'),
(127492, 0, 0, 0, 64, 33, 127638, 7, 'Majo - On gossip hello - Credit helping Majo mount');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 127492 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 127492, 0, 47, 48903, 8, 0, 'Majo - Mount credit if The Perfect Horse, of Course is in progress'),
(22, 1, 127492, 0, 48, 294034, 0, 1, 'Majo - Mount credit if Maxwell has been inspected');
