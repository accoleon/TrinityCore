-- Item 1092: Quel'Danas intro stage D (86849 Wrath Unleashed, 86850 Broken Sun, 86852 Light's Last Stand), the exit to
-- map 0 (Lady Liadrin 241068, Lor'themar Theron 236779 / 86733) and the Portals to Silvermoon City and to Stormwind.
-- creature guids 99401400..99401401, gameobject guids 99401400..99401403, areatrigger id 99401103.
-- C++: src/server/scripts/QuelThalas/QuelDanas/quel_danas_intro.cpp (the circle areatrigger, the scene scripts 3634 /
-- 3704 / 3641, the Sunwell ritual controller on Liadrin 237278, Imperatus, Sun's Ember).

-- ---------------------------------------------------------------- phases
-- 26781 (the sniff's Sunwell rows: Liadrin 237278, Turalyon 241625, the Void forces, the Sun's Embers): from Broken Sun
-- 86850 complete (its last objective is the arrival at the Sunwell) or rewarded.
DELETE FROM `phase_area` WHERE `PhaseId` = 26781 AND `AreaId` = 16182;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16182, 26781, 'Quel''Danas stage D, the Sunwell: Broken Sun 86850 complete or rewarded');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 26 AND `SourceGroup` = 26781 AND `SourceEntry` = 16182;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(26, 26781, 16182, 0, 0, 47, 0, 86850, 66, 0, '', 0, 0, 0, '', 'Apply Phase 26781 if quest 86850 state mask 66 (complete or rewarded)');

-- ---------------------------------------------------------------- sniff duplicates
-- Turalyon 237255 and Liadrin 237277 stand twice at the harbor; Imperatus is the ritual's summon, not a spawn.
DELETE FROM `creature` WHERE `guid` IN (99400248, 99400235) AND `id` IN (237255, 237277);
DELETE FROM `creature` WHERE `guid` IN (99400402, 99400413, 99400500) AND `id` = 244088;

-- ---------------------------------------------------------------- quest chain (QuestLineXQuest line 5811 order)
-- 86811 and 86848 -> 86849 -> 86850 -> 86852 -> 86733
DELETE FROM `quest_template_addon` WHERE `ID` IN (86850, 86852, 86733);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES (86850, 86849), (86852, 86850), (86733, 86852);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceEntry` = 86849;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(19, 0, 86849, 0, 0, 8, 0, 86811, 0, 0, '', 0, 0, 0, '', 'Wrath Unleashed: Ethereal Eradication rewarded'),
(19, 0, 86849, 0, 0, 8, 0, 86848, 0, 0, '', 0, 0, 0, '', 'Wrath Unleashed: Light''s Arsenal rewarded');
DELETE FROM `creature_queststarter` WHERE `quest` IN (86849, 86850, 86852, 86733);
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES (236978, 86849, 0), (237277, 86850, 0), (237278, 86852, 0), (236779, 86733, 0);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (237277, 237278, 241068, 236779);

-- ---------------------------------------------------------------- 86849: Turalyon's gossip (Aid Turalyon, 242871)
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 237255;
DELETE FROM `npc_text` WHERE `ID` IN (237345, 237209);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES (237345, 1, 288281, 0), (237209, 1, 286595, 0);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (38943, 38691);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (38943, 237345, 0), (38691, 237209, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38943, 38691);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `VerifiedBuild`) VALUES
(38943, 133285, 0, 0, 'Let''s drive this threat back!', 0, 0, 1, 0, 0, 0, 0, 0),
(38691, 132924, 0, 0, 'Nothing will get past me!', 0, 0, 1, 0, 0, 0, 0, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (237255, 237278);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (237255, 38943, 0), (237278, 38691, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (38943, 38691);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 38943, 0, 0, 0, 47, 0, 86849, 8, 0, '', 0, 0, 0, '', 'Turalyon option: Wrath Unleashed 86849 in progress'),
(15, 38943, 0, 0, 0, 48, 0, 461107, 0, 0, '', 0, 0, 0, '', 'Turalyon option: Aid Turalyon (461107) not yet done'),
(15, 38691, 0, 0, 0, 47, 0, 86852, 8, 0, '', 0, 0, 0, '', 'Liadrin option: Light''s Last Stand 86852 in progress'),
(15, 38691, 0, 0, 0, 48, 0, 460172, 0, 0, '', 0, 0, 0, '', 'Liadrin option: Speak with Liadrin (460172) not yet done');
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 237255;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `comment`) VALUES
(237255, 0, 0, 1, 62, 0, 100, 0, 38943, 0, 0, 0, 0, 72, 0, 0, 0, 7, 'On gossip 0 from menu 38943 selected - Close gossip, credit 242871 (Aid Turalyon)'),
(237255, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 33, 242871, 0, 0, 7, 'Linked - On gossip 0 from menu 38943 selected - Close gossip, credit 242871 (Aid Turalyon)');

-- ---------------------------------------------------------------- 86849: the circle of light and Channel Light
-- The bunny 247619 carries the circle (1243724); areatrigger 99401103 over it gives the extra action button (override
-- 1243706 -> Channel Light 1243718) to a player who aided Turalyon and has not channelled yet (C++).
DELETE FROM `creature_addon` WHERE `guid` = 99400223;
INSERT INTO `creature_addon` (`guid`, `PathId`, `mount`, `MountCreatureID`, `StandState`, `AnimTier`, `VisFlags`, `SheathState`, `PvPFlags`, `emote`, `aiAnimKit`, `movementAnimKit`, `meleeAnimKit`, `visibilityDistanceType`, `auras`) VALUES
(99400223, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, '1243724');
DELETE FROM `areatrigger_template` WHERE `Id` = 99401103 AND `IsCustom` = 1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `VerifiedBuild`) VALUES (99401103, 1, 1, 0);
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 99401103 AND `IsCustom` = 1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(99401103, 1, 99401103, 1, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 6, 6, 0, 0, 0, 0, 0, 0, '', 0);
DELETE FROM `areatrigger` WHERE `SpawnId` = 99401103;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99401103, 99401103, 1, 2858, '0', 11724.52, -4398.33, 8.61, 0, 0, 0, 0, 'at_quel_danas_light_circle', 'Harbor circle of light - Channel Light button for 86849', 0);
-- 1243714 (forced by Channel Light): its dummy effect targets the circle bunny
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 1243714;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 1243714, 0, 0, 31, 0, 3, 247619, 0, '', 0, 0, 0, '', 'Channel Light: the circle bunny 247619');
-- 1243735 (credit 247613, 4 s into the channel) plays the Behemoth retreat (1227168, scene 3634); the scene's end
-- credits 241382 (1227170).
DELETE FROM `spell_script_names` WHERE `spell_id` = 1243735;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (1243735, 'spell_quel_danas_channel_light_scene');
UPDATE `scene_template` SET `ScriptName` = 'scene_quel_danas_behemoth_retreat' WHERE `SceneId` = 3634;

-- ---------------------------------------------------------------- 86850: the Empowered Dragonhawk 237388 and scene 3704
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 237388;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 237388;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (237388, 1240327, 3, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 237388;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 237388, 1240327, 0, 0, 47, 0, 86850, 8, 0, '', 0, 0, 0, '', 'Empowered Dragonhawk: spellclick only with Broken Sun 86850 in progress'),
(18, 237388, 1240327, 0, 0, 48, 0, 457508, 0, 0, '', 0, 0, 0, '', 'Empowered Dragonhawk: spellclick only while the escape (457508) is not yet done');
UPDATE `scene_template` SET `ScriptName` = 'scene_quel_danas_flyaway' WHERE `SceneId` = 3704;
-- 1240328 Teleport (DNT): the flight lands on the dragonhawk perch at the Sunwell Ramparts (the sniff's landed dragonhawks
-- 246179 and Liadrin's landing spot)
DELETE FROM `spell_target_position` WHERE `ID` = 1240328 AND `EffectIndex` = 0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(1240328, 0, 0, 2858, 10779.60, -4589.00, 35.40, 6.2411, 0);

-- ---------------------------------------------------------------- 86852: Light's Last Stand
-- the ritual controller (Liadrin 237278), Imperatus 244088, the Sun's Embers 252627 (C++)
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `ScriptName` = 'npc_quel_danas_liadrin_sunwell' WHERE `entry` = 237278;
UPDATE `creature_template` SET `ScriptName` = 'npc_quel_danas_imperatus' WHERE `entry` = 244088;
UPDATE `creature_template` SET `ScriptName` = 'npc_quel_danas_suns_ember' WHERE `entry` = 252627;
-- the Void forces of the progress bar (241615 Voidborn Intruder, 244047 Void-Runed Disruptor, 241617 Voidmarked
-- Berserker, 259731 Voidswarm Reserve), the Voidmarked Intruder 244053 (credits 241615) and Imperatus are hostile
-- (stage B/C's faction 14, level scaling 2718); health and damage stay the DB2 values
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (241615, 244047, 241617, 259731, 244053, 244088);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 2718 WHERE `DifficultyID` = 0 AND `ContentTuningID` = 0 AND `Entry` IN (241615, 244047, 241617, 259731, 244053, 244088);
-- the 91 Voidswarm Reserves 259731 standing over the plaza are the reserve behind the front, scenery here: civilian
-- (flags_extra 0x2: no fight started, no call for help answered) and immune to players (unit_flags 0x100), so an area
-- spell cast at the front draws none of them. Hostile and attackable, one fight at the step point drew 12-19 of them
-- onto a level-80 player through Consecration, Blessed Hammer and Avenger's Shield, and the player died within
-- 30-40 s each time. The bar fills from the other three entries: 13 Voidborn Intruders alone fill it (8 points each).
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 2, `unit_flags` = `unit_flags` | 256 WHERE `entry` = 259731;
DELETE FROM `creature_text` WHERE `CreatureID` = 244088;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(244088, 0, 0, 'Pray to your petty well. It will not save you from Xal''atath!', 14, 0, 100, 0, 0, 0, 0, 0, 'Imperatus - aggro');
-- scene 3641 (1227608, the Sunwell after Imperatus): SceneScriptPackage 4582 '12.0 Intro - IGC SUN - The Sunwell'
DELETE FROM `scene_template` WHERE `SceneId` = 3641;
INSERT INTO `scene_template` (`SceneId`, `Flags`, `ScriptPackageID`, `Encrypted`, `ScriptName`) VALUES (3641, 17, 4582, 0, 'scene_quel_danas_sunwell');
-- 1261257 [DNT] Scene Complete: credit 241622 and the teleport to the open-world Sunwell entrance (map 0, uiMap 2424
-- 52.66,88.19)
DELETE FROM `spell_target_position` WHERE `ID` = 1261257 AND `EffectIndex` = 1;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(1261257, 1, 0, 0, 10088.0, -4618.45, 23.20, 5.3418, 0);

-- ---------------------------------------------------------------- map 0: the exit (86852 ender, 86733 giver)
-- Seen with Light's Last Stand 86852 complete or rewarded and Silvermoon Negotiations 86733 not rewarded.
DELETE FROM `creature` WHERE `guid` IN (99401400, 99401401);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `VerifiedBuild`) VALUES
(99401400, 241068, 0, 0, 0, '0', 0, 0, 0, 0, 10085.30, -4618.45, 23.20, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0), -- Lady Liadrin (86852 ender)
(99401401, 236779, 0, 0, 0, '0', 0, 0, 0, 0, 10085.30, -4614.29, 23.20, 0.0000, 300, 0, 0, 0, NULL, NULL, NULL, NULL, 0); -- Lor'themar Theron (86733 giver)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (241068, 236779);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(32, 5, 241068, 0, 0, 47, 0, 86852, 66, 0, '', 0, 0, 0, '', 'Lady Liadrin 241068 seen with Light''s Last Stand 86852 complete or rewarded'),
(32, 5, 241068, 0, 0, 47, 0, 86733, 64, 0, '', 1, 0, 0, '', 'Lady Liadrin 241068 seen until Silvermoon Negotiations 86733 is rewarded'),
(32, 5, 236779, 0, 0, 47, 0, 86852, 66, 0, '', 0, 0, 0, '', 'Lor''themar Theron 236779 seen with Light''s Last Stand 86852 complete or rewarded'),
(32, 5, 236779, 0, 0, 47, 0, 86733, 64, 0, '', 1, 0, 0, '', 'Lor''themar Theron 236779 seen until Silvermoon Negotiations 86733 is rewarded');

-- ---------------------------------------------------------------- portals
-- 613810 Portal to Silvermoon City (spell 1264716, target 17) in the Stormwind portal room and in Orgrimmar's (uiMap 85
-- 56.4,89); 523593 Portal to Stormwind (370479 -> 370477, which has its target position) in Silvermoon. Both seen once
-- Light's Last Stand 86852 is complete or rewarded.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99401400 AND 99401403;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401400, 613810, 0, 1519, 0, '0', 0, 0, 0, -1, -9096.62, 877.23, 68.14, 0.62, 0, 0, 0.305059, 0.952334, 300, 255, 1, '', NULL, 0),
(99401401, 613810, 1, 1637, 0, '0', 0, 0, 0, -1, 1454.60, -4487.40, 19.84, 4.02, 0, 0, 0.905091, -0.425219, 300, 255, 1, '', NULL, 0),
(99401402, 523593, 0, 15969, 0, '0', 0, 0, 0, -1, 8565.88, -4812.36, 45.86, 3.46, 0, 0, 0.987354, -0.158532, 300, 255, 1, '', NULL, 0);
DELETE FROM `spell_target_position` WHERE `ID` = 1264716 AND `EffectIndex` = 0;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(1264716, 0, 0, 0, 8547.42, -4818.44, 45.55, 3.9422, 0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` IN (613810, 523593);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(32, 8, 613810, 0, 0, 47, 0, 86852, 66, 0, '', 0, 0, 0, '', 'Portal to Silvermoon City seen with Light''s Last Stand 86852 complete or rewarded'),
(32, 8, 523593, 0, 0, 47, 0, 86852, 66, 0, '', 0, 0, 0, '', 'Portal to Stormwind (Silvermoon) seen with Light''s Last Stand 86852 complete or rewarded');
