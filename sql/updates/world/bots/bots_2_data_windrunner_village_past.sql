-- Face the Past (86781): arriving at the camp in Windrunner Village. The Past Keeps Watch (86634): the ranger constructs around
-- the village, activated with a click; an activated one stays a few seconds and a new one stands there half a minute later.
-- Points: the quest's own map point, Wowhead and the RestedXP guide. The click spell is a generic one without a cast time.

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99412001);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99412001, 99412001, 1, 0, 5519, -3338.5, 41.02, 0, 1, 'SmartAreaTriggerAI', 'Windrunner Village camp');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99412001);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99412001, 1, 99412001, 1, 15, 15);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99412001);
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99412001, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=12 AND `SourceEntry` IN (99412001);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99412001, 12, 0, 47, 0, 86781, 8, 0, '', 'Windrunner Village camp - while the quest is in progress'),
(22, 1, 99412001, 12, 0, 48, 0, 462463, 0, 0, '', 'Windrunner Village camp - until the objective is done');

DELETE FROM `smart_scripts` WHERE `source_type`=12 AND `entryorguid` IN (99412001);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(99412001, 12, 0, 0, 46, 0, 0, 33, 246476, 0, 7, 0, 0, 'Windrunner Village camp - On Enter - Kill Credit');

DELETE FROM `creature` WHERE `guid` IN (99412010, 99412011, 99412012, 99412013, 99412014, 99412015, 99412016, 99412017, 99412018, 99412019);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412010, 236360, 0, 5519.5, -3226.7, 39.84, 1.57, 300),
(99412011, 236360, 0, 5431.7, -3245.5, 48.13, 2.33, 300),
(99412012, 236360, 0, 5620, -3283.2, 42.21, 0.5, 300),
(99412013, 236360, 0, 5406.6, -3377.3, 44.71, 3.48, 300),
(99412014, 236360, 0, 5632.5, -3415, 35.51, 5.69, 300),
(99412015, 236360, 0, 5444.2, -3433.8, 44.74, 4.05, 300),
(99412016, 236360, 0, 5607.4, -3471.4, 35.66, 5.3, 300),
(99412017, 236360, 0, 5544.7, -3471.4, 39.71, 4.9, 300),
(99412018, 236360, 0, 5456.8, -3490.3, 38.88, 4.32, 300),
(99412019, 236360, 0, 5631.3, -3212.5, 38.06, 0.84, 300);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry`=236360;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (236360);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(236360, 36177, 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=236360;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 236360, 36177, 0, 0, 47, 0, 86634, 8, 0, '', 'Decrepit Ranger Construct - click while The Past Keeps Watch is in progress');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (236360);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(236360, 0, 0, 1, 73, 0, 0, 33, 246116, 0, 7, 0, 0, 'Decrepit Ranger Construct - On Spellclick - Credit Construct Activated'),
(236360, 0, 1, 2, 61, 0, 0, 83, 16777216, 0, 1, 0, 0, 'Decrepit Ranger Construct - Linked - Remove The Spell Click'),
(236360, 0, 2, 0, 61, 0, 0, 41, 5000, 30, 1, 0, 0, 'Decrepit Ranger Construct - Linked - Despawn And Respawn'),
(236360, 0, 3, 0, 11, 0, 0, 82, 16777216, 0, 1, 0, 0, 'Decrepit Ranger Construct - On Respawn - Add The Spell Click');
