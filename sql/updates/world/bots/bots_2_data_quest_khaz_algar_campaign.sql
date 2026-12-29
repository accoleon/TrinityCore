-- Khaz Algar campaign: Bring the Thunder (78544), Return to the Coreway (78545), Recompense (78546), The Hallowed Path (78658),
-- Into the Machine (78761), Where the Light Touches (78659), A Light in the Dark (78948).
-- 78544: six spots around the meadery take the Cinderhoney by a click; the spot is free again 20 s later. Baelgrim (212756) starts the
-- defense, and the nerubians of the three kinds the progress bar counts stand on the quest's map ring.
-- 78761: the server has no scenario for the Hall of Awakening, so coming to its portal credits the way in and the High Speaker.
-- 78948: Anduin (214273) brings the player to Alleria's place, where the chase ends (quest_a_light_in_the_dark credits it).
-- Estimates: number, places, health and damage of the nerubians, which of the three kinds the Saboteur and the Skyterror count as, the
-- options' texts of Adelgonn, and the landing point of 78948.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (212756, 216130, 212759, 212761, 217168, 217340, 217873, 217880, 217883, 218643, 222644);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry` IN (217340, 217883);
UPDATE `creature_template` SET `unit_flags`=`unit_flags`|33554432 WHERE `entry` IN (216130, 217168, 217873);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry`=212756;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry`=217880;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=1, `DamageModifier`=0.1 WHERE `Entry`=212759;
UPDATE `creature_template` SET `faction`=14, `KillCredit1`=217342 WHERE `entry`=222644;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=1, `DamageModifier`=0.1 WHERE `Entry`=222644;
UPDATE `creature_template` SET `faction`=14, `KillCredit1`=217343 WHERE `entry`=212761;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=2677, `HealthModifier`=0.3, `DamageModifier`=0.1 WHERE `Entry`=212761;

DELETE FROM `creature` WHERE `guid` BETWEEN 99640200 AND 99640234;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99640200, 217340, 2552, 0, 0, '0', 122288, 2733, -4715, 69.4, 0, 20, 0, 0),
(99640201, 217340, 2552, 0, 0, '0', 122288, 2745, -4725, 69.4, 0, 20, 0, 0),
(99640202, 217340, 2552, 0, 0, '0', 122288, 2720, -4715, 69.4, 0, 20, 0, 0),
(99640203, 217340, 2552, 0, 0, '0', 122288, 2712, -4728, 69.4, 0, 20, 0, 0),
(99640204, 217340, 2552, 0, 0, '0', 122288, 2738, -4742, 69.4, 0, 20, 0, 0),
(99640205, 217340, 2552, 0, 0, '0', 122288, 2750, -4735, 69.4, 0, 20, 0, 0),
(99640206, 212759, 2552, 0, 0, '0', 0, 2754.0, -4772.0, 69.4, 0.0, 60, 4, 1),
(99640207, 222644, 2552, 0, 0, '0', 0, 2803.0, -4763.0, 70.2, 2.4, 60, 4, 1),
(99640208, 212761, 2552, 0, 0, '0', 0, 2816.0, -4706.0, 60.9, 4.8, 60, 4, 1),
(99640209, 212759, 2552, 0, 0, '0', 0, 2780.0, -4725.0, 69.4, 0.92, 60, 4, 1),
(99640210, 222644, 2552, 0, 0, '0', 0, 2765.0, -4705.0, 69.4, 3.32, 60, 4, 1),
(99640211, 212761, 2552, 0, 0, '0', 0, 2735.0, -4690.0, 69.4, 5.72, 60, 4, 1),
(99640212, 212759, 2552, 0, 0, '0', 0, 2686.0, -4743.0, 69.6, 1.84, 60, 4, 1),
(99640213, 222644, 2552, 0, 0, '0', 0, 2690.0, -4720.0, 69.4, 4.24, 60, 4, 1),
(99640214, 212761, 2552, 0, 0, '0', 0, 2710.0, -4705.0, 69.4, 0.36, 60, 4, 1),
(99640215, 212759, 2552, 0, 0, '0', 0, 2700.0, -4735.0, 69.4, 2.76, 60, 4, 1),
(99640216, 222644, 2552, 0, 0, '0', 0, 2804.8, -4757.3, 70.7, 5.16, 60, 4, 1),
(99640217, 212761, 2552, 0, 0, '0', 0, 2810.8, -4709.0, 70.7, 1.28, 60, 4, 1),
(99640218, 212759, 2552, 0, 0, '0', 0, 2785.9, -4726.3, 69.4, 3.68, 60, 4, 1),
(99640219, 222644, 2552, 0, 0, '0', 0, 2761.5, -4700.1, 69.4, 6.08, 60, 4, 1),
(99640220, 212761, 2552, 0, 0, '0', 0, 2734.2, -4696.0, 69.4, 2.2, 60, 4, 1),
(99640221, 212759, 2552, 0, 0, '0', 0, 2690.6, -4739.1, 69.4, 4.6, 60, 4, 1),
(99640222, 222644, 2552, 0, 0, '0', 0, 2684.0, -4719.8, 69.4, 0.72, 60, 4, 1),
(99640223, 212761, 2552, 0, 0, '0', 0, 2714.3, -4709.2, 69.4, 3.12, 60, 4, 1),
(99640224, 212759, 2552, 0, 0, '0', 0, 2699.7, -4729.0, 69.4, 5.52, 60, 4, 1),
(99640225, 222644, 2552, 0, 0, '0', 0, 2806.1, -4699.2, 69.2, 1.64, 60, 4, 1),
(99640226, 212761, 2552, 0, 0, '0', 0, 2782.6, -4736.7, 69.4, 4.04, 60, 4, 1),
(99640227, 212759, 2552, 0, 0, '0', 0, 2771.0, -4694.6, 69.4, 0.16, 60, 4, 1),
(99640228, 222644, 2552, 0, 0, '0', 0, 2723.6, -4693.7, 69.4, 2.56, 60, 4, 1),
(99640229, 212761, 2552, 0, 0, '0', 0, 2685.4, -4708.9, 69.5, 4.96, 60, 4, 1),
(99640230, 212759, 2552, 0, 0, '0', 0, 2706.0, -4716.3, 69.4, 1.08, 60, 4, 1),
(99640231, 217873, 2552, 0, 0, '0', 0, 2464, -2208, 182.5, 0, 60, 0, 0),
(99640232, 217883, 2552, 0, 0, '0', 0, 2470.4, -2202.2, 182.2, 3.9, 30, 0, 0),
(99640233, 217168, 2601, 0, 0, '0', 0, 1761, -1531, -149.7, 0, 60, 0, 0),
(99640234, 216130, 2601, 0, 0, '0', 0, 3409.9, -2699.6, 331.6, 0, 60, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (212756, 213120, 214273, 217880, 217883);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(212756, 10212756),
(217883, 10217883),
(217880, 10217880),
(213120, 10213120),
(214273, 10214273);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (10212756, 10213120, 10214273, 10217880, 10217883);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10212756, 16777215, 0),
(10217883, 16777215, 0),
(10217880, 16777215, 0),
(10213120, 16777215, 0),
(10214273, 16777215, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10212756, 10213120, 10214273, 10217880, 10217883);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10212756, 120672, 0, 'I have finished setting up our defenses.', 1, 0),
(10217883, 137812, 0, 'What did you find?', 1, 0),
(10217880, 120762, 0, 'Let''s do it.', 1, 0),
(10213120, 120906, 0, 'I''m ready.', 1, 0),
(10214273, 122377, 0, 'I''m ready to catch up with Alleria. (Start the scenario).', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (212759, 212761, 217168, 217873, 218643, 222644) AND `id` BETWEEN 0 AND 0;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (212756, 216130, 217880) AND `id` BETWEEN 0 AND 1;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (217340, 217883) AND `id` BETWEEN 0 AND 2;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (214273) AND `id` BETWEEN 100 AND 202;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (213120) AND `id` BETWEEN 101 AND 201;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(214273, 0, 100, 0, 64, 0, 0, 0, 0, 0, 33, 214273, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On gossip hello - Quest Credit'),
(213120, 0, 101, 0, 64, 0, 0, 0, 0, 0, 33, 217591, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On gossip hello - Quest Credit'),
(213120, 0, 102, 0, 64, 0, 0, 0, 0, 0, 33, 217667, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On gossip hello - Quest Credit'),
(217340, 0, 0, 1, 64, 0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Cinderhoney spot - On gossip hello - Close Gossip'),
(217340, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 217340, 0, 7, 0, 0, 0, 0, 'Cinderhoney spot - On gossip hello - Quest Credit'),
(217340, 0, 2, 0, 61, 0, 0, 0, 0, 0, 41, 0, 0, 1, 0, 0, 0, 0, 'Cinderhoney spot - On gossip hello - Despawn'),
(212756, 0, 0, 1, 62, 10212756, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Baelgrim - On option selected - Close Gossip'),
(212756, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 217349, 0, 7, 0, 0, 0, 0, 'Baelgrim - On option selected - Quest Credit'),
(218643, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(212759, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(222644, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(212761, 0, 0, 0, 37, 0, 0, 0, 0, 0, 116, 5, 0, 1, 0, 0, 0, 0, 'On AI init - Corpse Lasts 5 s'),
(217873, 0, 0, 0, 10, 2, 20, 0, 0, 1, 33, 217873, 0, 7, 0, 0, 0, 0, 'Return to Merrix - OOC LOS player 20 yd - Quest Credit'),
(217883, 0, 0, 1, 62, 10217883, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Adelgonn - On option selected - Close Gossip'),
(217883, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 218494, 0, 7, 0, 0, 0, 0, 'Adelgonn - On option selected - Quest Credit'),
(217883, 0, 2, 0, 61, 0, 0, 0, 0, 0, 33, 217918, 0, 7, 0, 0, 0, 0, 'Adelgonn - On option selected - Quest Credit'),
(217880, 0, 0, 1, 62, 10217880, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Merrix - On option selected - Close Gossip'),
(217880, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 217871, 0, 7, 0, 0, 0, 0, 'Merrix - On option selected - Quest Credit'),
(213120, 0, 200, 201, 62, 10213120, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Close Gossip'),
(213120, 0, 201, 0, 61, 0, 0, 0, 0, 0, 33, 218445, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Quest Credit'),
(216130, 0, 0, 1, 10, 2, 8, 0, 0, 1, 33, 216130, 0, 7, 0, 0, 0, 0, 'Hall of Awakening - OOC LOS player 8 yd - Quest Credit'),
(216130, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 217407, 0, 7, 0, 0, 0, 0, 'Hall of Awakening - OOC LOS player 8 yd - Quest Credit'),
(217168, 0, 0, 0, 10, 2, 30, 0, 0, 1, 33, 217168, 0, 7, 0, 0, 0, 0, 'Aegis Wall - OOC LOS player 30 yd - Quest Credit'),
(214273, 0, 200, 201, 62, 10214273, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Close Gossip'),
(214273, 0, 201, 202, 61, 0, 0, 0, 0, 0, 33, 229989, 0, 7, 0, 0, 0, 0, 'Anduin Wrynn - On option selected - Quest Credit'),
(214273, 0, 202, 0, 61, 0, 0, 0, 0, 0, 62, 2601, 0, 7, 2974.6, 1411, 562.2, 0, 'Anduin Wrynn - On option selected - Carry The Player');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10212756 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10213120 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10214273 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10217880 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10217883 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (216130, 217168, 217340, 217873);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 217340, 0, 0, 9, 0, 78544, 0, 0, '', 0, 'Cinderhoney spot - only while Bring the Thunder is taken'),
(22, 1, 217340, 0, 0, 48, 0, 446543, 0, 6, '', 1, 'Cinderhoney spot - until six defenses are placed'),
(15, 10212756, 0, 0, 0, 48, 0, 446543, 0, 6, '', 0, 'Baelgrim - once six defenses are placed'),
(15, 10212756, 0, 0, 0, 48, 0, 446556, 0, 0, '', 0, 'Baelgrim - until the defense has begun'),
(22, 1, 217873, 0, 0, 9, 0, 78545, 0, 0, '', 0, 'Return to Merrix - only while the quest is taken'),
(15, 10217883, 0, 0, 0, 9, 0, 78546, 0, 0, '', 0, 'Adelgonn - only while Recompense is taken'),
(15, 10217880, 0, 0, 0, 48, 0, 446834, 0, 1, '', 0, 'Merrix - once the debriefing is heard'),
(15, 10217880, 0, 0, 0, 48, 0, 449389, 0, 0, '', 0, 'Merrix - until the Coreway is restored'),
(15, 10213120, 0, 0, 0, 9, 0, 78658, 0, 0, '', 0, 'Anduin Wrynn - only while The Hallowed Path is taken'),
(15, 10213120, 0, 0, 0, 48, 0, 445977, 0, 0, '', 0, 'Anduin Wrynn - until the talk is credited'),
(22, 1, 216130, 0, 0, 9, 0, 78761, 0, 0, '', 0, 'Hall of Awakening - only while Into the Machine is taken'),
(22, 1, 217168, 0, 0, 9, 0, 78659, 0, 0, '', 0, 'Aegis Wall - only while the quest is taken'),
(15, 10214273, 0, 0, 0, 9, 0, 78948, 0, 0, '', 0, 'Anduin Wrynn - only while A Light in the Dark is taken'),
(15, 10214273, 0, 0, 0, 48, 0, 448171, 0, 0, '', 0, 'Anduin Wrynn - until Xal''atath is defeated');

DELETE FROM `quest_template_addon` WHERE `ID`=78948;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(78948, 'quest_a_light_in_the_dark');
