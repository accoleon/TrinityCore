-- Credits, loot, vendors and prerequisites of quests on the human guide routes.

-- Quests that ask the player to reach a place: a server areatrigger (sphere radius 10, z on the navmesh) gives the credit.
DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99463001 AND 99463099;
DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN 99463001 AND 99463099 AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` BETWEEN 99463001 AND 99463099 AND `IsCustom` = 1;
DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` BETWEEN 99463001 AND 99463099;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99463001, 1, 0, 0, 0, 0),
(99463002, 1, 0, 0, 0, 0),
(99463003, 1, 0, 0, 0, 0),
(99463004, 1, 0, 0, 0, 0),
(99463005, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(99463001, 1, 99463001, 1, -1, 0, 10, 10, '', 0),
(99463002, 1, 99463002, 1, -1, 0, 10, 10, '', 0),
(99463003, 1, 99463003, 1, -1, 0, 10, 10, '', 0),
(99463004, 1, 99463004, 1, -1, 0, 10, 10, '', 0),
(99463005, 1, 99463005, 1, -1, 0, 10, 10, '', 0);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99463001, 99463001, 1, 1643, '0', 534, 870, 8.25, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'A Very Precious Cargo (50002) - Find the Precious Cargo', 0),
(99463002, 99463002, 1, 0, '0', 7276, -4217, 87.65, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village', 0),
(99463003, 99463003, 1, 0, '0', 7293, -4254, 84.48, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village', 0),
(99463004, 99463004, 1, 2552, '0', 3759, -3251, 342.46, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Thunderhead Butt (78294) - Durzan and Belzt reunited', 0),
(99463005, 99463005, 1, 2444, '0', 3511, -1324, 103.86, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Without Purpose (70148) - Find Talon Ethrethi', 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(99463001, 12, 0, 0, 46, 0, 0, 33, 132725, 0, 7, 'A Very Precious Cargo (50002) - Find the Precious Cargo'),
(99463002, 12, 0, 0, 46, 0, 0, 33, 239973, 0, 7, 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99463003, 12, 0, 0, 46, 0, 0, 33, 239973, 0, 7, 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99463004, 12, 0, 1, 46, 0, 0, 33, 223398, 0, 7, 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99463004, 12, 1, 0, 61, 0, 0, 33, 213690, 0, 7, 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99463005, 12, 0, 0, 46, 0, 0, 33, 194289, 0, 7, 'Without Purpose (70148) - Find Talon Ethrethi');

-- Client areatriggers (AreaTrigger.db2) of five exploration quests.
DELETE FROM `areatrigger_involvedrelation` WHERE `id` IN (5876, 6034, 6213, 6238, 6327);
INSERT INTO `areatrigger_involvedrelation` (`id`, `quest`) VALUES (5876, 25325), (6034, 26512), (6213, 26930), (6238, 27152), (6327, 27704);

-- Free Your Mind, the Rest Follows (25298): the Twilight Servitor's menu 11281 holds the draught option.
UPDATE `creature_template_gossip` SET `MenuID` = 11281 WHERE `CreatureID` = 39644;
UPDATE `gossip_menu_option` SET `GossipOptionID` = 37486 WHERE `MenuID` = 11281 AND `OptionID` = 0;
-- Elementary! (25303): each crucible is activated by using it.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (39730, 39736, 39737, 39738);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (39644, 39730, 39736, 39737, 39738);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (39644, 39730, 39736, 39737, 39738);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(39644, 0, 0, 1, 62, 11281, 0, 72, 0, 0, 7, 'Twilight Servitor - On Gossip Option 0 Selected - Close Gossip'),
(39644, 0, 1, 2, 61, 0, 0, 33, 39719, 0, 7, 'Twilight Servitor - On Link - Quest Credit ''Free Your Mind, the Rest Follows'''),
(39644, 0, 2, 0, 61, 0, 0, 41, 1, 20, 1, 'Twilight Servitor - On Link - Despawn, Respawn In 20 s'),
(39730, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Crucible of Fire - On Gossip Hello - Close Gossip'),
(39730, 0, 1, 0, 61, 0, 0, 33, 39727, 0, 7, 'Crucible of Fire - On Link - Quest Credit ''Elementary!'''),
(39736, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Crucible of Air - On Gossip Hello - Close Gossip'),
(39736, 0, 1, 0, 61, 0, 0, 33, 39739, 0, 7, 'Crucible of Air - On Link - Quest Credit ''Elementary!'''),
(39737, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Crucible of Earth - On Gossip Hello - Close Gossip'),
(39737, 0, 1, 0, 61, 0, 0, 33, 39741, 0, 7, 'Crucible of Earth - On Link - Quest Credit ''Elementary!'''),
(39738, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Crucible of Water - On Gossip Hello - Close Gossip'),
(39738, 0, 1, 0, 61, 0, 0, 33, 39740, 0, 7, 'Crucible of Water - On Link - Quest Credit ''Elementary!''');
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 11281) OR (`SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN (39730, 39736, 39737, 39738));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, 11281, 0, 0, 0, 9, 0, 25298, 0, 0, 'Twilight Servitor - the draught is offered on quest 25298'),
(22, 1, 39730, 0, 0, 9, 0, 25303, 0, 0, 'Crucible - activated on quest 25303'),
(22, 1, 39736, 0, 0, 9, 0, 25303, 0, 0, 'Crucible - activated on quest 25303'),
(22, 1, 39737, 0, 0, 9, 0, 25303, 0, 0, 'Crucible - activated on quest 25303'),
(22, 1, 39738, 0, 0, 9, 0, 25303, 0, 0, 'Crucible - activated on quest 25303');

-- Fair Breeze, Light Bloom (86737): Rommath hands the arcane projector over when spoken to.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 236583;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 236583;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(236583, 0, 0, 1, 64, 72, 0, 7, 'Grand Magister Rommath - On Gossip Hello - Close Gossip'),
(236583, 0, 1, 0, 61, 33, 236583, 7, 'Grand Magister Rommath - On Link - Quest Credit ''Fair Breeze, Light Bloom''');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` = 236583;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 236583, 0, 0, 9, 0, 86737, 0, 0, 'Grand Magister Rommath - spoken to on quest 86737');

-- The Stoat Hunt (48077): the stoats are hunted, so they can be attacked.
UPDATE `creature_template` SET `faction` = 7, `BaseAttackTime` = 2000 WHERE `entry` = 125327 AND `faction` = 35;

-- Opals and Runes (79176): Bevrusi trades the quest's opal (218085) for the Speakeasy Passrune.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 128 WHERE `entry` = 217072;
DELETE FROM `npc_vendor` WHERE `entry` = 217072 AND `item` = 217414;
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`, `VerifiedBuild`) VALUES (217072, 0, 217414, 0, 0, 8549, 1, 0);

-- Assemble the Defenses (67033) and Ceremonial Drums (42622): loot under the chests' personal loot ids; the small drum's spawns.
DELETE FROM `gameobject_loot_template` WHERE (`Entry`, `ItemType`, `Item`) IN ((111808, 0, 194512), (66503, 0, 138197));
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`) VALUES
(111808, 0, 194512, 100, 1, 1, 0, 1, 1),
(66503, 0, 138197, 100, 1, 1, 0, 1, 1);
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99543300 AND 99543319;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99543300, 250905, 1220, '0', 0, 0, 0, -1, 4016.9, 4306.92, 767.784, 0.767592, 0, 0, -0.374443, -0.92725, 60, 255, 1),
(99543301, 250905, 1220, '0', 0, 0, 0, -1, 4044.76, 4339.15, 768.136, 4.74092, 0, 0, -0.696948, 0.717122, 60, 255, 1),
(99543302, 250905, 1220, '0', 0, 0, 0, -1, 4101.54, 4336.33, 768.106, 5.43364, 0, 0, -0.412113, 0.911133, 60, 255, 1),
(99543303, 250905, 1220, '0', 0, 0, 0, -1, 4257.69, 4284.65, 738.147, 4.77469, 0, 0, -0.68474, 0.728787, 60, 255, 1),
(99543304, 250905, 1220, '0', 0, 0, 0, -1, 4248.57, 4255.62, 738.154, 1.71164, 0, 0, -0.755108, -0.6556, 60, 255, 1),
(99543305, 250905, 1220, '0', 0, 0, 0, -1, 4227.78, 4243.89, 739.371, 1.67472, 0, 0, -0.74288, -0.669425, 60, 255, 1);

-- Quests that lead to a zone's first quest are breadcrumbs, not its prerequisite; 27958 is offered while 27957 is open.
UPDATE `quest_template_addon` SET `PrevQuestID` = 0 WHERE (`ID`, `PrevQuestID`) IN ((25478, 28504), (26682, 26701), (27317, 28284), (27713, 27927), (28418, 28667), (28826, 28825), (27958, 27957));
UPDATE `quest_template_addon` SET `NextQuestID` = 0 WHERE `ID` IN (26417, 28688) AND `NextQuestID` = 26278;
INSERT INTO `quest_template_addon` (`ID`, `BreadcrumbForQuestId`) VALUES
(28504, 25478), (26701, 26682), (28284, 27317), (27927, 27713), (28667, 28418), (28825, 28826), (26417, 26278), (28688, 26278)
ON DUPLICATE KEY UPDATE `BreadcrumbForQuestId` = VALUES(`BreadcrumbForQuestId`);

-- Breach (79105): the ten citizens at the guide's points; speaking to one casts the credit spell of label 3454 and he leaves.
-- What's Yours Is Mine (30945): its giver Steelbender Doshu, at the guide's point.
DELETE FROM `creature` WHERE `guid` BETWEEN 99543320 AND 99543330;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99543320, 222425, 2731, '0', 2317.78, -1528.12, 2029.4, 0, 60),
(99543321, 222424, 2731, '0', 2302.66, -1519.38, 2029.0, 0, 60),
(99543322, 222426, 2731, '0', 2293.84, -1529.47, 2028.3, 0, 60),
(99543323, 222474, 2731, '0', 2277.28, -1521.37, 2029.5, 0, 60),
(99543324, 222446, 2731, '0', 2299.3, -1480.06, 2033.3, 0, 60),
(99543325, 222447, 2731, '0', 2300.68, -1467.01, 2033.4, 0, 60),
(99543326, 222445, 2731, '0', 2276.56, -1464.04, 2033.7, 0, 60),
(99543327, 222473, 2731, '0', 2246.74, -1459.27, 2036.3, 0, 60),
(99543328, 222433, 2731, '0', 2225.32, -1461.88, 2037.3, 0, 60),
(99543329, 222449, 2731, '0', 2220.04, -1479.16, 2036.6, 0, 60),
(99543330, 61496, 870, '0', 4335.99, 874.3, 108.6, 0, 120);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI', `faction` = 35 WHERE `entry` IN (222425, 222424, 222426, 222474, 222446, 222447, 222445, 222473, 222433, 222449);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (222425, 222424, 222426, 222474, 222446, 222447, 222445, 222473, 222433, 222449);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(222425, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Professor Pallin - On Gossip Hello - Close Gossip'),
(222425, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Professor Pallin - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222425, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Professor Pallin - On Link - Despawn, Respawn In 60 s'),
(222424, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Sabriana Sorrowgaze - On Gossip Hello - Close Gossip'),
(222424, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Sabriana Sorrowgaze - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222424, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Sabriana Sorrowgaze - On Link - Despawn, Respawn In 60 s'),
(222426, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Lianna Tai - On Gossip Hello - Close Gossip'),
(222426, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Lianna Tai - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222426, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Lianna Tai - On Link - Despawn, Respawn In 60 s'),
(222474, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Glaciela Rimebang - On Gossip Hello - Close Gossip'),
(222474, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Glaciela Rimebang - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222474, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Glaciela Rimebang - On Link - Despawn, Respawn In 60 s'),
(222446, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Sandra Bartan - On Gossip Hello - Close Gossip'),
(222446, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Sandra Bartan - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222446, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Sandra Bartan - On Link - Despawn, Respawn In 60 s'),
(222447, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Ol'' Toomba - On Gossip Hello - Close Gossip'),
(222447, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Ol'' Toomba - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222447, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Ol'' Toomba - On Link - Despawn, Respawn In 60 s'),
(222445, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Amisi Azuregaze - On Gossip Hello - Close Gossip'),
(222445, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Amisi Azuregaze - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222445, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Amisi Azuregaze - On Link - Despawn, Respawn In 60 s'),
(222473, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Fialla Sweetberry - On Gossip Hello - Close Gossip'),
(222473, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Fialla Sweetberry - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222473, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Fialla Sweetberry - On Link - Despawn, Respawn In 60 s'),
(222433, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Lucian Trias - On Gossip Hello - Close Gossip'),
(222433, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Lucian Trias - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222433, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Lucian Trias - On Link - Despawn, Respawn In 60 s'),
(222449, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Kizi Copperclip - On Gossip Hello - Close Gossip'),
(222449, 0, 1, 2, 61, 0, 0, 134, 447052, 2, 7, 'Kizi Copperclip - On Link - Invoker Casts The ''Citizens saved'' Credit'),
(222449, 0, 2, 0, 61, 0, 0, 41, 1, 60, 1, 'Kizi Copperclip - On Link - Despawn, Respawn In 60 s');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN (222425, 222424, 222426, 222474, 222446, 222447, 222445, 222473, 222433, 222449);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 222425, 0, 0, 9, 0, 79105, 0, 0, 'Professor Pallin - spoken to on quest 79105'),
(22, 1, 222424, 0, 0, 9, 0, 79105, 0, 0, 'Sabriana Sorrowgaze - spoken to on quest 79105'),
(22, 1, 222426, 0, 0, 9, 0, 79105, 0, 0, 'Lianna Tai - spoken to on quest 79105'),
(22, 1, 222474, 0, 0, 9, 0, 79105, 0, 0, 'Glaciela Rimebang - spoken to on quest 79105'),
(22, 1, 222446, 0, 0, 9, 0, 79105, 0, 0, 'Sandra Bartan - spoken to on quest 79105'),
(22, 1, 222447, 0, 0, 9, 0, 79105, 0, 0, 'Ol'' Toomba - spoken to on quest 79105'),
(22, 1, 222445, 0, 0, 9, 0, 79105, 0, 0, 'Amisi Azuregaze - spoken to on quest 79105'),
(22, 1, 222473, 0, 0, 9, 0, 79105, 0, 0, 'Fialla Sweetberry - spoken to on quest 79105'),
(22, 1, 222433, 0, 0, 9, 0, 79105, 0, 0, 'Lucian Trias - spoken to on quest 79105'),
(22, 1, 222449, 0, 0, 9, 0, 79105, 0, 0, 'Kizi Copperclip - spoken to on quest 79105');

-- To Wake a Giant (78759): using the giant applies the salve and wakes him; both credits need a creature template.
INSERT IGNORE INTO `creature_template` (`entry`, `name`, `faction`, `npcflag`, `unit_class`, `unit_flags`, `unit_flags2`, `type`, `flags_extra`, `VerifiedBuild`) VALUES
(218046, 'Elemental Salve applied to Mountain Giant', 35, 0, 1, 0, 2048, 7, 128, 0),
(233300, 'Mountain Giant woken up', 35, 0, 1, 0, 2048, 7, 128, 0);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (218046, 233300);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`) VALUES
(218046, 0, 11686, 1, 1, 0), (233300, 0, 11686, 1, 1, 0);
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 217509;
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 217509;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(217509, 0, 0, 1, 64, 0, 0, 72, 0, 0, 7, 'Slumbering Mountain Giant - On Gossip Hello - Close Gossip'),
(217509, 0, 1, 2, 61, 0, 0, 33, 218046, 0, 7, 'Slumbering Mountain Giant - On Link - Quest Credit ''To Wake a Giant'' (salve)'),
(217509, 0, 2, 0, 61, 0, 0, 33, 233300, 0, 7, 'Slumbering Mountain Giant - On Link - Quest Credit ''To Wake a Giant'' (woken up)');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` = 217509;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(22, 1, 217509, 0, 0, 9, 0, 78759, 0, 0, 'Slumbering Mountain Giant - used on quest 78759');

-- Items that start a quest dropped only for a player already on a quest that asks for them, so the quest could not be taken.
-- The core itself stops the drop once the item's quest is taken.
UPDATE `creature_loot_template` SET `QuestRequired` = 0 WHERE `QuestRequired` = 1 AND `ItemType` = 0 AND `Item` IN (
    49932, 55181, 58117, 61310, 61378, 61505, 62483, 63250, 189361, 191127, 193874, 191904, 194031, 210050, 212595, 217352, 214504, 224772, 114984, 116173, 115593, 113103, 114972, 115278, 115281, 114877, 115507, 114023, 115008, 174212, 175982, 226854);
UPDATE `gameobject_loot_template` SET `QuestRequired` = 0 WHERE `QuestRequired` = 1 AND `ItemType` = 0 AND `Item` IN (
    49932, 55181, 58117, 61310, 61378, 61505, 62483, 63250, 189361, 191127, 193874, 191904, 194031, 210050, 212595, 217352, 214504, 224772, 114984, 116173, 115593, 113103, 114972, 115278, 115281, 114877, 115507, 114023, 115008, 174212, 175982, 226854);
