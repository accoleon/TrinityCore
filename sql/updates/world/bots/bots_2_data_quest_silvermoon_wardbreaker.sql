-- Silvermoon City, Magister Aradis's Wardbreaker: Unraveling Wards (89200), Outschemed (89201), Cutting a Key (89205) and Break and Enter
-- (89206).
-- 89200: the five Warded Conduits. The use of each casts its own Wardbreaking spell, which credits that conduit's hidden objective; each of
-- those counts one conduit as sabotaged.
-- 89201 and 89206: the ward's circle gives the extra action button Exhaust Wardbreaker (1229234 and 1232113), whose spell credits the ward;
-- the button goes with the circle or with the credit. 89206 is taken inside its circle, so accepting it gives the button too.
-- 89205: the three items lying in the house are creatures with a spell click, the disenchanting spell of each.
-- 89206: each Coalescing Soul Shard (527392) in the cellar releases an attacker on the player who destroys it, a Released Imp (241902) or a
-- Sayaadi Guard (241903), at the quest's own level.
-- Places: quest_poi_points, heights included. Estimates: the circles' radius of 10 yd, which shard releases which attacker. The attackers at the conduits, the ward's barrier and the
-- teleporters between the conduits are not there.

UPDATE `gameobject_template` SET `Data10`=1229017 WHERE `entry`=527223;
UPDATE `gameobject_template` SET `Data10`=1229018 WHERE `entry`=527225;
UPDATE `gameobject_template` SET `Data10`=1229019 WHERE `entry`=527226;
UPDATE `gameobject_template` SET `Data10`=1229020 WHERE `entry`=527228;
UPDATE `gameobject_template` SET `Data10`=1229021 WHERE `entry`=527229;

DELETE FROM `gameobject` WHERE `guid` IN (99945400, 99945401, 99945402, 99945403, 99945404);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945400, 527223, 9137, -4847, 8, 0, 0, 1, 60, 255, 1),
(99945401, 527225, 8977, -4719, 151, 0, 0, 1, 60, 255, 1),
(99945402, 527226, 8943, -4818, 268, 0, 0, 1, 60, 255, 1),
(99945403, 527228, 8334, -4839, 289, 0, 0, 1, 60, 255, 1),
(99945404, 527229, 8506, -4221, 67, 0, 0, 1, 60, 255, 1);

UPDATE `creature_template` SET `npcflag`=16777216, `unit_flags`=768 WHERE `entry` IN (242999, 243002, 243003);

DELETE FROM `creature` WHERE `guid` IN (99998600, 99998601, 99998602);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99998600, 242999, 8627, -4761, 28, 0, 60),
(99998601, 243002, 8633, -4762, 29, 0, 60),
(99998602, 243003, 8627, -4760, 27.4, 0, 60);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (242999, 243002, 243003);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(242999, 1254594, 1, 0),
(243002, 1254599, 1, 0),
(243003, 1254598, 1, 0);

DELETE FROM `areatrigger` WHERE `SpawnId` IN (99945400, 99945401);
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `ScriptName`, `Comment`) VALUES
(99945400, 99945400, 1, 0, 8367, -4398, 29.8, 0, 'SmartAreaTriggerAI', 'Outschemed 89201 - the circle at Dawnblaze\'s ward'),
(99945401, 99945401, 1, 0, 9140, -4861, 6.3, 0, 'SmartAreaTriggerAI', 'Break and Enter 89206 - the circle at the fel ward');

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (99945400, 99945401) AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99945400, 1, 99945400, 1, 10, 10),
(99945401, 1, 99945401, 1, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id` IN (99945400, 99945401) AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(99945400, 1, 1),
(99945401, 1, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((32, 8, 527223, 0), (32, 8, 527225, 0), (32, 8, 527226, 0), (32, 8, 527228, 0), (32, 8, 527229, 0), (18, 242999, 1254594, 0), (18, 243002, 1254599, 0), (18, 243003, 1254598, 0), (22, 1, 99945400, 12), (22, 1, 99945401, 12));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 8, 527223, 0, 0, 47, 0, 89200, 8, 0, '', 0, 'Warded Conduit: seen while Unraveling Wards is in progress'),
(32, 8, 527225, 0, 0, 47, 0, 89200, 8, 0, '', 0, 'Warded Conduit: seen while Unraveling Wards is in progress'),
(32, 8, 527226, 0, 0, 47, 0, 89200, 8, 0, '', 0, 'Warded Conduit: seen while Unraveling Wards is in progress'),
(32, 8, 527228, 0, 0, 47, 0, 89200, 8, 0, '', 0, 'Warded Conduit: seen while Unraveling Wards is in progress'),
(32, 8, 527229, 0, 0, 47, 0, 89200, 8, 0, '', 0, 'Warded Conduit: seen while Unraveling Wards is in progress'),
(18, 242999, 1254594, 0, 0, 47, 0, 89205, 8, 0, '', 0, 'Cutting a Key: disenchanted while the quest is in progress'),
(18, 242999, 1254594, 0, 0, 48, 0, 461163, 0, 1, '', 0, 'Cutting a Key: disenchanted once the Wardbreaker is placed'),
(18, 242999, 1254594, 0, 0, 48, 0, 464957, 0, 0, '', 0, 'Cutting a Key: each item is disenchanted once'),
(18, 243002, 1254599, 0, 0, 47, 0, 89205, 8, 0, '', 0, 'Cutting a Key: disenchanted while the quest is in progress'),
(18, 243002, 1254599, 0, 0, 48, 0, 461163, 0, 1, '', 0, 'Cutting a Key: disenchanted once the Wardbreaker is placed'),
(18, 243002, 1254599, 0, 0, 48, 0, 464958, 0, 0, '', 0, 'Cutting a Key: each item is disenchanted once'),
(18, 243003, 1254598, 0, 0, 47, 0, 89205, 8, 0, '', 0, 'Cutting a Key: disenchanted while the quest is in progress'),
(18, 243003, 1254598, 0, 0, 48, 0, 461163, 0, 1, '', 0, 'Cutting a Key: disenchanted once the Wardbreaker is placed'),
(18, 243003, 1254598, 0, 0, 48, 0, 464959, 0, 0, '', 0, 'Cutting a Key: each item is disenchanted once'),
(22, 1, 99945400, 12, 0, 47, 0, 89201, 8, 0, '', 0, 'Dawnblaze\'s ward: the button while the quest is in progress'),
(22, 1, 99945400, 12, 0, 48, 0, 460640, 0, 0, '', 0, 'Dawnblaze\'s ward: the button until its objective is done'),
(22, 1, 99945401, 12, 0, 47, 0, 89206, 8, 0, '', 0, 'Aradis\'s fel ward: the button while the quest is in progress'),
(22, 1, 99945401, 12, 0, 48, 0, 461166, 0, 0, '', 0, 'Aradis\'s fel ward: the button until its objective is done');

INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(89200, 'SmartQuest'),
(89201, 'SmartQuest'),
(89206, 'SmartQuest')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((99945400, 12), (99945401, 12), (89200, 5), (89201, 5), (89206, 5));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(99945400, 12, 0, 0, 46, 0, 0, 0, 0, 134, 1229234, 2, 7, 0, 'Dawnblaze\'s ward - Player Enters - Give The Button'),
(99945400, 12, 1, 0, 88, 0, 0, 0, 0, 28, 1229234, 0, 7, 0, 'Dawnblaze\'s ward - Player Leaves - Take The Button'),
(99945401, 12, 0, 0, 46, 0, 0, 0, 0, 134, 1232113, 2, 7, 0, 'Aradis\'s fel ward - Player Enters - Give The Button'),
(99945401, 12, 1, 0, 88, 0, 0, 0, 0, 28, 1232113, 0, 7, 0, 'Aradis\'s fel ward - Player Leaves - Take The Button'),
(89200, 5, 0, 0, 48, 460601, 0, 0, 0, 33, 242063, 0, 7, 0, 'Unraveling Wards - Conduit 1 Broken - Credit Warded Conduit Sabotaged'),
(89200, 5, 1, 0, 48, 460602, 0, 0, 0, 33, 242063, 0, 7, 0, 'Unraveling Wards - Conduit 2 Broken - Credit Warded Conduit Sabotaged'),
(89200, 5, 2, 0, 48, 460603, 0, 0, 0, 33, 242063, 0, 7, 0, 'Unraveling Wards - Conduit 3 Broken - Credit Warded Conduit Sabotaged'),
(89200, 5, 3, 0, 48, 460604, 0, 0, 0, 33, 242063, 0, 7, 0, 'Unraveling Wards - Conduit 4 Broken - Credit Warded Conduit Sabotaged'),
(89200, 5, 4, 0, 48, 460605, 0, 0, 0, 33, 242063, 0, 7, 0, 'Unraveling Wards - Conduit 5 Broken - Credit Warded Conduit Sabotaged'),
(89201, 5, 0, 0, 48, 460640, 0, 0, 0, 28, 1229234, 0, 7, 0, 'Outschemed - Ward Destroyed - Take The Button'),
(89206, 5, 0, 0, 47, 0, 0, 0, 0, 134, 1232113, 2, 7, 0, 'Break and Enter - Accepted Inside The Circle - Give The Button'),
(89206, 5, 1, 0, 48, 461166, 0, 0, 0, 28, 1232113, 0, 7, 0, 'Break and Enter - Ward Destroyed - Take The Button');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (241902, 241903);
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3085 WHERE `Entry` IN (241902, 241903) AND `DifficultyID`=0;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=527392;

DELETE FROM `smart_scripts` WHERE (`source_type`=0 AND `entryorguid` IN (241902, 241903)) OR (`source_type`=1 AND `entryorguid` BETWEEN -99560085 AND -99560080);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `target_type`, `comment`) VALUES
(241902, 0, 0, 0, 54, 2, 14, 0, 0, 0, 1, 'Released Imp - Just Summoned - Set Faction Monster'),
(241903, 0, 0, 0, 54, 2, 14, 0, 0, 0, 1, 'Sayaadi Guard - Just Summoned - Set Faction Monster'),
(-99560080, 1, 0, 0, 64, 12, 241902, 4, 30000, 1, 1, 'Coalescing Soul Shard - Used - Release An Imp On The User'),
(-99560081, 1, 0, 0, 64, 12, 241903, 4, 30000, 1, 1, 'Coalescing Soul Shard - Used - Release A Guard On The User'),
(-99560082, 1, 0, 0, 64, 12, 241902, 4, 30000, 1, 1, 'Coalescing Soul Shard - Used - Release An Imp On The User'),
(-99560083, 1, 0, 0, 64, 12, 241903, 4, 30000, 1, 1, 'Coalescing Soul Shard - Used - Release A Guard On The User'),
(-99560084, 1, 0, 0, 64, 12, 241902, 4, 30000, 1, 1, 'Coalescing Soul Shard - Used - Release An Imp On The User'),
(-99560085, 1, 0, 0, 64, 12, 241903, 4, 30000, 1, 1, 'Coalescing Soul Shard - Used - Release A Guard On The User');
