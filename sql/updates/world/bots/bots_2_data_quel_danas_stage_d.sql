-- Quel'Danas intro stage D (86849 Wrath Unleashed, 86850 Broken Sun, 86852 Light's Last Stand), the exit to
-- map 0 (Lady Liadrin 241068, Lor'themar Theron 236779 / 86733) and the Portals to Silvermoon City and to Stormwind.
-- creature guids 99401400..99401401, gameobject guids 99401400..99401403, areatrigger id 99401103.
-- C++: src/server/scripts/QuelThalas/QuelDanas/quel_danas_intro.cpp (the circle areatrigger, the scene scripts 3634 /
-- 3704 / 3641, the Sunwell ritual controller on Liadrin 237278, Imperatus, Sun's Ember).
-- ---------------------------------------------------------------- phases
-- 26781 (the sniff's Sunwell rows: Liadrin 237278, Turalyon 241625, the Void forces, the Sun's Embers): from Broken Sun
-- 86850 complete (its last objective is the arrival at the Sunwell) or rewarded.
-- ---------------------------------------------------------------- sniff duplicates
-- Turalyon 237255 and Liadrin 237277 stand twice at the harbor; Imperatus is the ritual's summon, not a spawn.
-- ---------------------------------------------------------------- quest chain (QuestLineXQuest line 5811 order)
-- 86811 and 86848 -> 86849 -> 86850 -> 86852 -> 86733
-- ---------------------------------------------------------------- 86849: Turalyon's gossip (Aid Turalyon, 242871)
-- ---------------------------------------------------------------- 86849: the circle of light and Channel Light
-- The bunny 247619 carries the circle (1243724); areatrigger 99401103 over it gives the extra action button (override
-- 1243706 -> Channel Light 1243718) to a player who aided Turalyon and has not channelled yet (C++).
-- 1243714 (forced by Channel Light): its dummy effect targets the circle bunny
-- 1243735 (credit 247613, 4 s into the channel) plays the Behemoth retreat (1227168, scene 3634); the scene's end
-- credits 241382 (1227170).
-- ---------------------------------------------------------------- 86850: the Empowered Dragonhawk 237388 and scene 3704
-- 1240328 Teleport (DNT): the flight lands on the dragonhawk perch at the Sunwell Ramparts (the sniff's landed dragonhawks
-- 246179 and Liadrin's landing spot)
-- ---------------------------------------------------------------- 86852: Light's Last Stand
-- the ritual controller (Liadrin 237278), Imperatus 244088, the Sun's Embers 252627 (C++)
-- the Void forces of the progress bar (241615 Voidborn Intruder, 244047 Void-Runed Disruptor, 241617 Voidmarked
-- Berserker, 259731 Voidswarm Reserve), the Voidmarked Intruder 244053 (credits 241615) and Imperatus are hostile
-- (stage B/C's faction 14, level scaling 2718); health and damage stay the DB2 values
-- the 91 Voidswarm Reserves 259731 standing over the plaza are the reserve behind the front, scenery here: civilian
-- (flags_extra 0x2: no fight started, no call for help answered) and immune to players (unit_flags 0x100), so an area
-- spell cast at the front draws none of them. Hostile and attackable, one fight at the step point drew 12-19 of them
-- onto a level-80 player through Consecration, Blessed Hammer and Avenger's Shield, and the player died within
-- 30-40 s each time. The bar fills from the other three entries: 13 Voidborn Intruders alone fill it (8 points each).
-- scene 3641 (1227608, the Sunwell after Imperatus): SceneScriptPackage 4582 '12.0 Intro - IGC SUN - The Sunwell'
-- 1261257 [DNT] Scene Complete: credit 241622 and the teleport to the open-world Sunwell entrance (map 0, uiMap 2424
-- 52.66,88.19)
-- ---------------------------------------------------------------- map 0: the exit (86852 ender, 86733 giver)
-- Seen with Light's Last Stand 86852 complete or rewarded and Silvermoon Negotiations 86733 not rewarded.
-- Lady Liadrin (86852 ender)
-- Lor'themar Theron (86733 giver)
-- ---------------------------------------------------------------- portals
-- 613810 Portal to Silvermoon City (spell 1264716, target 17) in the Stormwind portal room and in Orgrimmar's (uiMap 85
-- 56.4,89); 523593 Portal to Stormwind (370479 -> 370477, which has its target position) in Silvermoon. Both seen once
-- Light's Last Stand 86852 is complete or rewarded.

DELETE FROM `areatrigger` WHERE `SpawnId`=99401103;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99401103, 99401103, 1, 2858, 11724.52, -4398.33, 8.61, 0, 'at_quel_danas_light_circle', 'Harbor circle of light - Channel Light button for 86849');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99401103;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99401103, 1, 99401103, 1, 6, 6);

DELETE FROM `areatrigger_template` WHERE `Id`=99401103;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99401103, 1, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((13, 1, 1243714), (15, 38691, 0), (15, 38943, 0), (18, 237388, 1240327), (19, 0, 86849), (26, 26781, 16182), (32, 5, 236779), (32, 5, 241068), (32, 8, 523593), (32, 8, 613810));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 1243714, 0, 0, 31, 0, 3, 247619, 0, '', 0, 'Channel Light: the circle bunny 247619'),
(15, 38691, 0, 0, 0, 47, 0, 86852, 8, 0, '', 0, 'Liadrin option: Light\'s Last Stand 86852 in progress'),
(15, 38691, 0, 0, 0, 48, 0, 460172, 0, 0, '', 0, 'Liadrin option: Speak with Liadrin (460172) not yet done'),
(15, 38943, 0, 0, 0, 47, 0, 86849, 8, 0, '', 0, 'Turalyon option: Wrath Unleashed 86849 in progress'),
(15, 38943, 0, 0, 0, 48, 0, 461107, 0, 0, '', 0, 'Turalyon option: Aid Turalyon (461107) not yet done'),
(18, 237388, 1240327, 0, 0, 47, 0, 86850, 8, 0, '', 0, 'Empowered Dragonhawk: spellclick only with Broken Sun 86850 in progress'),
(18, 237388, 1240327, 0, 0, 48, 0, 457508, 0, 0, '', 0, 'Empowered Dragonhawk: spellclick only while the escape (457508) is not yet done'),
(19, 0, 86849, 0, 0, 8, 0, 86811, 0, 0, '', 0, 'Wrath Unleashed: Ethereal Eradication rewarded'),
(19, 0, 86849, 0, 0, 8, 0, 86848, 0, 0, '', 0, 'Wrath Unleashed: Light\'s Arsenal rewarded'),
(26, 26781, 16182, 0, 0, 47, 0, 86850, 66, 0, '', 0, 'Apply Phase 26781 if quest 86850 state mask 66 (complete or rewarded)'),
(32, 5, 236779, 0, 0, 47, 0, 86733, 64, 0, '', 1, 'Lor\'themar Theron 236779 seen until Silvermoon Negotiations 86733 is rewarded'),
(32, 5, 236779, 0, 0, 47, 0, 86852, 66, 0, '', 0, 'Lor\'themar Theron 236779 seen with Light\'s Last Stand 86852 complete or rewarded'),
(32, 5, 241068, 0, 0, 47, 0, 86733, 64, 0, '', 1, 'Lady Liadrin 241068 seen until Silvermoon Negotiations 86733 is rewarded'),
(32, 5, 241068, 0, 0, 47, 0, 86852, 66, 0, '', 0, 'Lady Liadrin 241068 seen with Light\'s Last Stand 86852 complete or rewarded'),
(32, 8, 523593, 0, 0, 47, 0, 86852, 66, 0, '', 0, 'Portal to Stormwind (Silvermoon) seen with Light\'s Last Stand 86852 complete or rewarded'),
(32, 8, 613810, 0, 0, 47, 0, 86852, 66, 0, '', 0, 'Portal to Silvermoon City seen with Light\'s Last Stand 86852 complete or rewarded');

DELETE FROM `creature` WHERE `guid` IN (99401400, 99401401);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `spawntimesecs`) VALUES
(99401400, 241068, 10085.3, -4618.45, 23.2, 300),
(99401401, 236779, 10085.3, -4614.29, 23.2, 300);

DELETE FROM `creature_addon` WHERE `guid`=99400223;
INSERT INTO `creature_addon` (`guid`, `auras`) VALUES
(99400223, '1243724');

DELETE FROM `creature_queststarter` WHERE `id` IN (236779, 237277, 237278);
DELETE FROM `creature_queststarter` WHERE `id`=236978 AND `quest`=86849;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(236779, 86733),
(236978, 86849),
(237277, 86850),
(237278, 86852);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (236779, 241068);
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=237388;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (241615, 241617, 244047, 244053);
UPDATE `creature_template` SET `faction`=14, `ScriptName`='npc_quel_danas_imperatus' WHERE `entry`=244088;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_quel_danas_suns_ember' WHERE `entry`=252627;
UPDATE `creature_template` SET `faction`=14, `unit_flags`=256, `flags_extra`=2 WHERE `entry`=259731;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (241615, 241617, 244047, 244053, 244088, 259731);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(241615, 0, 2718, 11, 0.9, 1, 320875, 0),
(241617, 0, 2718, 11, 7, 2, 320877, 0),
(244047, 0, 2718, 11, 2, 1, 323473, 0),
(244053, 0, 2718, 11, 1, 1, 323479, 0),
(244088, 0, 2718, 11, 5, 1, 323516, 2147483720),
(259731, 0, 2718, 11, 1.5, 1, 342920, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (237255, 237278);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(237255, 38943),
(237278, 38691);

DELETE FROM `creature_text` WHERE `CreatureID`=244088;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `comment`) VALUES
(244088, 0, 0, 'Pray to your petty well. It will not save you from Xal\'atath!', 14, 100, 'Imperatus - aggro');

DELETE FROM `gameobject` WHERE `guid` IN (99401400, 99401401, 99401402);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99401400, 613810, 0, 1519, -9096.62, 877.23, 68.14, 0.62, 0.305059, 0.952334, 300, 255, 1),
(99401401, 613810, 1, 1637, 1454.6, -4487.4, 19.84, 4.02, 0.905091, -0.425219, 300, 255, 1),
(99401402, 523593, 0, 15969, 8565.88, -4812.36, 45.86, 3.46, 0.987354, -0.158532, 300, 255, 1);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38691, 38943);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(38691, 237209),
(38943, 237345);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38691, 38943);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(38691, 132924, 0, 'Nothing will get past me!', 1),
(38943, 133285, 0, 'Let\'s drive this threat back!', 1);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=237388;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(237388, 1240327, 3);

DELETE FROM `npc_text` WHERE `ID` IN (237209, 237345);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(237209, 1, 286595),
(237345, 1, 288281);

DELETE FROM `phase_area` WHERE `AreaId`=16182 AND `PhaseId`=26781;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(16182, 26781, 'Quel\'Danas stage D, the Sunwell: Broken Sun 86850 complete or rewarded');

DELETE FROM `quest_template_addon` WHERE `ID` IN (86733, 86850, 86852);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(86733, 86852),
(86850, 86849),
(86852, 86850);

DELETE FROM `scene_template` WHERE `SceneId`=3641;
INSERT INTO `scene_template` (`SceneId`, `Flags`, `ScriptPackageID`, `ScriptName`) VALUES
(3641, 17, 4582, 'scene_quel_danas_sunwell');
UPDATE `scene_template` SET `ScriptName`='scene_quel_danas_behemoth_retreat' WHERE `SceneId`=3634;
UPDATE `scene_template` SET `ScriptName`='scene_quel_danas_flyaway' WHERE `SceneId`=3704;

DELETE FROM `smart_scripts` WHERE `entryorguid`=237255 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(237255, 0, 0, 1, 62, 38943, 72, 0, 7, 'On gossip 0 from menu 38943 selected - Close gossip, credit 242871 (Aid Turalyon)'),
(237255, 0, 1, 0, 61, 0, 33, 242871, 7, 'Linked - On gossip 0 from menu 38943 selected - Close gossip, credit 242871 (Aid Turalyon)');

DELETE FROM `spell_script_names` WHERE `spell_id`=1243735;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1243735, 'spell_quel_danas_channel_light_scene');

DELETE FROM `spell_target_position` WHERE `ID` IN (1240328, 1261257, 1264716);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(1240328, 0, 0, 2858, 10779.6, -4589, 35.4, 6.2411),
(1261257, 1, 0, 0, 10088, -4618.45, 23.2, 5.3418),
(1264716, 0, 0, 0, 8547.42, -4818.44, 45.55, 3.9422);
