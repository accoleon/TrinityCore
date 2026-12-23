-- Earthen (map 2739) and Haranir (map 2694) starter quests completable in-zone with functional data
-- (not retail-accurate: no retail coordinates exist; the Zygor guide points are the position source).
-- Earthen: 79200 "Who am I?", 79201 + 83328 "The Analysis Interface".
-- Haranir: 90958 "Roots Above All" (ender row + the Outsider's Gear source).
-- creature guids 99275074..99275089 are above the slice DB's max creature guid (99275073).
-- Earthen NPC templates are used nowhere else: SmartAI on the credit creatures, the questgivers flagged per spawn.
-- Floor-less guide points: the bot walks to z 0 there (no collision floor under the point), below the creature's line of sight.
-- A twin of each credit creature on that floor.
-- Haranir: the Outsider's Gear pile (the "Mysterious Voice" point) beside guide step 3's point (1249, 862): the step's completion
-- condition reads the progress bar (objective 1), which a bot cannot evaluate, so the quest has to complete while it stands there. Phase 26622.
-- Quest relations.
-- Credit sources: a player moving within 16 yd (3D: a bot that walks to a floor-less guide point stands at z 0, up to 11 yd below the creature) in line of sight of the creature gets its credit (SMART_EVENT_OOC_LOS, once per second).
-- Player::KilledMonsterCredit ignores a player without the quest, and the quest's own sequencing orders 79200 idx 1-3 by the quest's Order column (223037, 225995, 223038).
-- (SMART_EVENT_UPDATE (event_type 60) timers do tick on these creatures while a player is within grid activation range (Map::Update); the LOS event is the trigger
-- because it names the invoker to credit. SMART_EVENT_UPDATE_IC (event_type 0) needs the creature engaged, and a 0/0 repeat fires once.)
-- Outsider's Gear pile: a player on 90958 who finished the sludger objective (13 of 245117, bar weight 104) and has not got the item
-- objective yet gets item 246129 (conditions below), once per 3 s in line of sight.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=246284;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 246284, 0, 0, 9, 0, 90958, 0, 0, '', 'Outsider\'s Gear LOS - player has 90958 in progress'),
(22, 1, 246284, 0, 0, 48, 0, 462363, 0, 13, '', 'Outsider\'s Gear LOS - sludger objective 462363 done (13)'),
(22, 1, 246284, 0, 0, 48, 0, 462388, 0, 0, '', 'Outsider\'s Gear LOS - item objective 462388 not yet credited');

DELETE FROM `creature` WHERE `guid` IN (99275075, 99275076, 99275077, 99275078, 99275079, 99275080, 99275081, 99275082, 99275083, 99275085, 99275086, 99275087, 99275088, 99275089);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`) VALUES
(99275075, 222024, 2739, 0, 0, 0, 1433.13, -240.304, 5.5, 4.7, NULL),
(99275076, 223110, 2739, 0, 0, 0, 1365.51, -210.745, 5.5, 3.1, NULL),
(99275077, 221887, 2739, 0, 0, 0, 1432.06, -24.452, 11.4, 4.7, 3),
(99275078, 221891, 2739, 0, 0, 0, 1434.13, -24.452, 11.4, 4.7, 3),
(99275079, 224809, 2739, 0, 0, 0, 1447.64, -13.036, 11.4, 4.7, NULL),
(99275080, 224797, 2739, 0, 0, 0, 1418.02, -13.213, 11.4, 4.7, NULL),
(99275081, 224810, 2739, 0, 0, 0, 1432.83, 22.718, 11.8, 4.7, NULL),
(99275082, 221888, 2739, 0, 0, 0, 1401.56, 107.236, 25, 4.7, 3),
(99275083, 246284, 2694, 15355, 15928, 26622, 1249, 858, 1328.1, 0, NULL),
(99275085, 222024, 2739, 0, 0, 0, 1433.13, -240.304, 0, 4.7, NULL),
(99275086, 223110, 2739, 0, 0, 0, 1365.51, -210.745, 0, 4.7, NULL),
(99275087, 224809, 2739, 0, 0, 0, 1447.64, -13.036, 0, 4.7, NULL),
(99275088, 224797, 2739, 0, 0, 0, 1418.02, -13.213, 0, 4.7, NULL),
(99275089, 224810, 2739, 0, 0, 0, 1432.83, 22.718, 0, 4.7, NULL);

DELETE FROM `creature_questender` WHERE `id` IN (221887, 221888);
DELETE FROM `creature_questender` WHERE `id`=245102 AND `quest`=90958;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(221887, 79200),
(221888, 79201),
(221888, 83328),
(245102, 90958);

DELETE FROM `creature_queststarter` WHERE `id`=221839;
DELETE FROM `creature_queststarter` WHERE `id`=221891 AND `quest` IN (79201, 83328);
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(221839, 79200),
(221891, 79201),
(221891, 83328);

UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry` IN (222024, 223110, 224797, 224809, 224810);
UPDATE `creature_template` SET `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=246284;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (222024, 223110, 224797, 224809, 224810, 246284);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(222024, 0, 0, 0, 10, 2, 16, 1000, 1000, 33, 223036, 0, 7, 'Diagnostics Scanner - Out of combat LOS - credit 223036 to the invoker (79200)'),
(223110, 0, 0, 1, 10, 2, 16, 1000, 1000, 33, 223037, 0, 7, 'Cognitive Scanner - Out of combat LOS - credit 223037 to the invoker (79200)'),
(223110, 0, 1, 2, 61, 0, 0, 0, 0, 33, 225995, 0, 7, 'Cognitive Scanner - Linked - credit 225995 to the invoker (79200)'),
(223110, 0, 2, 0, 61, 0, 0, 0, 0, 33, 223038, 0, 7, 'Cognitive Scanner - Linked - credit 223038 to the invoker (79200)'),
(224797, 0, 0, 0, 10, 2, 16, 1000, 1000, 33, 222569, 0, 7, 'Secondary Interface - Out of combat LOS - credit 222569 to the invoker (79201/83328)'),
(224809, 0, 0, 0, 10, 2, 16, 1000, 1000, 33, 222568, 0, 7, 'Primary Interface - Out of combat LOS - credit 222568 to the invoker (79201/83328)'),
(224810, 0, 0, 0, 10, 2, 16, 1000, 1000, 33, 222570, 0, 7, 'Tertiary Interface - Out of combat LOS - credit 222570 to the invoker (79201/83328)'),
(246284, 0, 0, 0, 10, 1, 12, 3000, 3000, 56, 246129, 1, 7, 'Outsider\'s Gear - Out of combat LOS - give item 246129 (90958 Mysterious Voice)');
