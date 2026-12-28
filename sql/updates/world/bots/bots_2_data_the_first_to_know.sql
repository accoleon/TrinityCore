-- The First to Know (90907): entering the governor's office, and the lockbox beside the secretary.
-- Points: the quest's own map points. The click spell is a generic one without a cast time; the retail spell is not known.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99412000);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99412000, 99412000, 1, 0, 5880, -4301, 114.53, 0, 1, 'SmartAreaTriggerAI', 'Governor office in Tranquillien');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99412000);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99412000, 1, 99412000, 1, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99412000);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99412000, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=12 AND `SourceEntry` IN (99412000);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99412000, 12, 0, 47, 0, 90907, 8, 0, '', 'Governor office in Tranquillien - while the quest is in progress'),
(22, 1, 99412000, 12, 0, 48, 0, 461785, 0, 0, '', 'Governor office in Tranquillien - until the objective is done');

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99412000);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(99412000, 12, 0, 0, 46, 0, 0, 33, 240448, 0, 7, 0, 0, 'Governor office in Tranquillien - On Enter - Kill Credit');

DELETE FROM `creature` WHERE `guid` IN (99412003);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412003, 241275, 0, 5873.5, -4294.5, 114.64, 0, 300);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry`=241275;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (241275);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(241275, 36177, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=241275;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 241275, 36177, 0, 0, 47, 0, 90907, 8, 0, '', 'Suspicious Lockbox - click while The First to Know is in progress'),
(18, 241275, 36177, 0, 0, 48, 0, 461786, 0, 1, '', 'Suspicious Lockbox - click once Secretary Faloria is questioned'),
(18, 241275, 36177, 0, 0, 48, 0, 461787, 0, 0, '', 'Suspicious Lockbox - click until it is investigated');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (241275);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(241275, 0, 0, 0, 73, 0, 0, 33, 241275, 0, 7, 0, 0, 'Suspicious Lockbox - On Spellclick - Credit Lockbox Investigated');
