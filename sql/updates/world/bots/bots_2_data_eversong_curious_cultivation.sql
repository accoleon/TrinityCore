-- Eversong Woods, Curious Cultivation (86742): the three growths, Arator at the grove and at the runestone, the seed.
-- The flower's lock casts Inspecting 1229748 (credits 244430 and 242268). The Infested Lynx and the Lightbloated
-- Magister are clicked for the sister spells 1235093 (244429) and 1235090 (244428); quest_poi_points places those two
-- hidden objectives at the points where both guides name the lynx and the magister.
-- The seed lies on the ground beside the Grovewarden once its kill is credited, and drops from a Grovewarden killed after
-- that. A corpse's loot is filled before its kill is credited, so the crediting corpse holds no seed: the one on the ground
-- is the way then. A seed picked up before the kill objective is done counts for nothing, and its maximum count of one
-- refuses every later one, so both ask for that objective by condition. The spoken lines are broadcast texts 285224 and
-- 285225.
-- Points: quest_poi_points, z from the walkable floor. Estimates: the entry and model of the Strange Seed (no data
-- names them), the Arator entry at the runestone and where both Arators stand, the poses, when the two lines are spoken.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=1 AND `SourceGroup`=237394 AND `SourceEntry`=253386;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (251764, 251769);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (251871, 252596) AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (236736, 251871);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (508217, 8386742);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(1, 237394, 253386, 0, 0, 47, 0, 86742, 8, 0, '', 0, 'Light-Pulsing Seed drop - Curious Cultivation in progress'),
(1, 237394, 253386, 0, 0, 48, 0, 459572, 0, 1, '', 0, 'Light-Pulsing Seed drop - the Grovewarden kill is credited'),
(1, 237394, 253386, 0, 0, 48, 0, 465229, 0, 0, '', 0, 'Light-Pulsing Seed drop - not yet picked up'),
(18, 251764, 1235093, 0, 0, 47, 0, 86742, 8, 0, '', 0, 'Infested Lynx click - Curious Cultivation in progress'),
(18, 251764, 1235093, 0, 0, 48, 0, 460817, 0, 0, '', 0, 'Infested Lynx click - not yet examined'),
(18, 251769, 1235090, 0, 0, 47, 0, 86742, 8, 0, '', 0, 'Lightbloated Magister click - Curious Cultivation in progress'),
(18, 251769, 1235090, 0, 0, 48, 0, 460816, 0, 0, '', 0, 'Lightbloated Magister click - not yet examined'),
(22, 1, 251871, 0, 0, 47, 0, 86742, 8, 0, '', 0, 'Arator - found while Curious Cultivation is in progress'),
(22, 1, 251871, 0, 0, 48, 0, 459570, 0, 3, '', 0, 'Arator - found once the growths are examined'),
(22, 1, 251871, 0, 0, 48, 0, 459657, 0, 0, '', 0, 'Arator - found once'),
(22, 1, 252596, 0, 0, 47, 0, 86742, 8, 0, '', 0, 'Safe place - met while Curious Cultivation is in progress'),
(22, 1, 252596, 0, 0, 48, 0, 465229, 0, 1, '', 0, 'Safe place - met once the seed is picked up'),
(22, 1, 252596, 0, 0, 48, 0, 465228, 0, 0, '', 0, 'Safe place - met once'),
(32, 5, 236736, 0, 0, 48, 0, 465229, 0, 1, '', 0, 'Arator at the runestone - visible once the seed is picked up'),
(32, 5, 236736, 0, 1, 8, 0, 86742, 0, 0, '', 0, 'Arator at the runestone - visible once Curious Cultivation is rewarded'),
(32, 5, 236736, 0, 1, 8, 0, 86744, 0, 0, '', 1, 'Arator at the runestone - visible until Seeking Truth is rewarded'),
(32, 5, 251871, 0, 0, 47, 0, 86742, 8, 0, '', 0, 'Arator at the grove - visible while Curious Cultivation is in progress'),
(32, 5, 251871, 0, 0, 48, 0, 465229, 0, 1, '', 1, 'Arator at the grove - visible until the seed is picked up'),
(32, 8, 508217, 0, 0, 48, 0, 460815, 0, 1, '', 1, 'Lightbloom Flower Growth - visible until examined'),
(32, 8, 8386742, 0, 0, 48, 0, 459572, 0, 1, '', 0, 'Strange Seed - visible once the Grovewarden is dead'),
(32, 8, 8386742, 0, 0, 48, 0, 465229, 0, 0, '', 0, 'Strange Seed - visible until picked up');

DELETE FROM `creature` WHERE `guid` BETWEEN 99596001 AND 99596005;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99596001, 251764, 0, 0, 6676, -3636, 40.81, 0.8, 60),
(99596002, 251769, 0, 0, 6665, -3841, 70.9, 2.2, 60),
(99596003, 251871, 0, 1, 6609.5, -3981.5, 90.25, 5.5, 60),
(99596004, 252596, 0, 0, 6681, -4175, 105.41, 0, 60),
(99596005, 236736, 0, 1, 6678.5, -4180, 105.48, 0.9, 60);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry` IN (251764, 251769);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=251871;
UPDATE `creature_template` SET `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry`=252596;

-- 1262917 = the lynx's own cosmetic feign death; stand state 7 = lying.
DELETE FROM `creature_template_addon` WHERE `entry` IN (251764, 251769);
INSERT INTO `creature_template_addon` (`entry`, `StandState`, `auras`) VALUES
(251764, 0, '1262917'),
(251769, 7, '1229735');

DELETE FROM `creature_text` WHERE `CreatureID`=251871;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `Sound`, `BroadcastTextId`, `comment`) VALUES
(251871, 0, 0, 'Quickly, there\'s a runestone nearby. Let\'s get to safety and take a look.', 12, 100, 299929, 285224, 'Arator - Grovewarden dead');

DELETE FROM `gameobject` WHERE `guid` IN (99596000, 99596006);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99596000, 508217, 0, 6834, -3689, 72.81, 0, 1, 10, 255, 1),
(99596006, 8386742, 0, 6612, -3988, 92.43, 0, 1, 10, 255, 1);

DELETE FROM `gameobject_template` WHERE `entry`=8386742;
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `IconName`, `size`, `Data20`, `Data23`, `AIName`) VALUES
(8386742, 10, 22995, 'Strange Seed', 'questinteract', 0.4, 1, 1, 'SmartGameObjectAI');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (251764, 251769);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(251764, 1235093, 1),
(251769, 1235090, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (251871, 252596);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=8386742;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(251871, 0, 0, 0, 10, 1, 15, 1, 33, 251871, 0, 7, 0, 0, 'Arator - Player Within 15 Yards - Credit The Meeting'),
(252596, 0, 0, 1, 10, 1, 12, 1, 33, 252596, 0, 7, 0, 0, 'Safe Place - Player Within 12 Yards - Credit The Meeting'),
(252596, 0, 1, 0, 61, 0, 0, 0, 1, 2, 0, 19, 236903, 25, 'Safe Place - Linked - Orweyna Talks'),
(8386742, 1, 0, 0, 64, 1, 0, 0, 56, 253386, 1, 7, 0, 0, 'Strange Seed - On Use - Give Light-Pulsing Seed');
