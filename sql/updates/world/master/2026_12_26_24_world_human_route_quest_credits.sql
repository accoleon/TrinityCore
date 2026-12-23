-- Credits, loot, vendors and prerequisites of quests on the human guide routes.

-- Quests that ask the player to reach a place: a server areatrigger (sphere radius 10, z on the navmesh) gives the credit.
DELETE FROM `areatrigger` WHERE `SpawnId` BETWEEN 99462001 AND 99462099;
DELETE FROM `areatrigger_create_properties` WHERE `Id` BETWEEN 99462001 AND 99462099 AND `IsCustom` = 1;
DELETE FROM `areatrigger_template` WHERE `Id` BETWEEN 99462001 AND 99462099 AND `IsCustom` = 1;
DELETE FROM `smart_scripts` WHERE `source_type` = 12 AND `entryorguid` BETWEEN 99462001 AND 99462099;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `ActionSetId`, `ActionSetFlags`, `VerifiedBuild`) VALUES
(99462001, 1, 0, 0, 0, 0),
(99462002, 1, 0, 0, 0, 0),
(99462003, 1, 0, 0, 0, 0),
(99462004, 1, 0, 0, 0, 0),
(99462005, 1, 0, 0, 0, 0),
(99462006, 1, 0, 0, 0, 0),
(99462007, 1, 0, 0, 0, 0),
(99462008, 1, 0, 0, 0, 0);
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `AnimId`, `Shape`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(99462001, 1, 99462001, 1, -1, 0, 10, 10, '', 0),
(99462002, 1, 99462002, 1, -1, 0, 10, 10, '', 0),
(99462003, 1, 99462003, 1, -1, 0, 10, 10, '', 0),
(99462004, 1, 99462004, 1, -1, 0, 10, 10, '', 0),
(99462005, 1, 99462005, 1, -1, 0, 10, 10, '', 0),
(99462006, 1, 99462006, 1, -1, 0, 10, 10, '', 0),
(99462007, 1, 99462007, 1, -1, 0, 10, 10, '', 0),
(99462008, 1, 99462008, 1, -1, 0, 10, 10, '', 0);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `SpawnDifficulties`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `PhaseId`, `PhaseGroup`, `ScriptName`, `Comment`, `VerifiedBuild`) VALUES
(99462001, 99462001, 1, 1643, '0', 534, 870, 8.25, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'A Very Precious Cargo (50002) - Find the Precious Cargo', 0),
(99462002, 99462002, 1, 0, '0', 7276, -4217, 87.65, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village', 0),
(99462003, 99462003, 1, 0, '0', 7293, -4254, 84.48, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village', 0),
(99462004, 99462004, 1, 2552, '0', 3759, -3251, 342.46, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Thunderhead Butt (78294) - Durzan and Belzt reunited', 0),
(99462005, 99462005, 1, 2444, '0', 3511, -1324, 103.86, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Without Purpose (70148) - Find Talon Ethrethi', 0),
(99462006, 99462006, 1, 2552, '0', 2443, -4062, 45.86, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'To Wake a Giant (78759) - Mountain Giant woken up', 0),
(99462007, 99462007, 1, 1, '0', 5705, -3154, 1594.7, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Through the Dream (25325) - explored', 0),
(99462008, 99462008, 1, 0, '0', -9192, -2310, 89.36, 0, 1, 0, 0, 'SmartAreaTriggerAI', 'Tuning the Gnomecorder (26512) - explored', 0);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(99462001, 12, 0, 0, 46, 0, 0, 33, 132725, 0, 7, 'A Very Precious Cargo (50002) - Find the Precious Cargo'),
(99462002, 12, 0, 0, 46, 0, 0, 33, 239973, 0, 7, 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99462003, 12, 0, 0, 46, 0, 0, 33, 239973, 0, 7, 'Fair Breeze, Light Bloom (86737) - Reach Fairbreeze Village'),
(99462004, 12, 0, 1, 46, 0, 0, 33, 223398, 0, 7, 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99462004, 12, 1, 0, 61, 0, 0, 33, 213690, 0, 7, 'Thunderhead Butt (78294) - Durzan and Belzt reunited'),
(99462005, 12, 0, 0, 46, 0, 0, 33, 194289, 0, 7, 'Without Purpose (70148) - Find Talon Ethrethi'),
(99462006, 12, 0, 0, 46, 0, 0, 33, 233300, 0, 7, 'To Wake a Giant (78759) - Mountain Giant woken up'),
(99462007, 12, 0, 0, 46, 0, 0, 15, 25325, 0, 7, 'Through the Dream (25325) - explored'),
(99462008, 12, 0, 0, 46, 0, 0, 15, 26512, 0, 7, 'Tuning the Gnomecorder (26512) - explored');

-- Client areatriggers (AreaTrigger.db2) of three exploration quests.
DELETE FROM `areatrigger_involvedrelation` WHERE `id` IN (6213, 6238, 6327);
INSERT INTO `areatrigger_involvedrelation` (`id`, `quest`) VALUES (6213, 26930), (6238, 27152), (6327, 27704);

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
