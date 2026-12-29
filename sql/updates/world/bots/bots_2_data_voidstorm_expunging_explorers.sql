-- Voidstorm, Expunging Explorers (91560) and Calculated Culling (93801): the cooking pot that mixes the antidote, the
-- infected Philanas, Ren'dorei scouts and Riftwalker Lorn, the cured Philanas who offers 93801, and its Netherwasp Drones.
-- Sources: the points of the pot, Philanas, Lorn and the scouts are those of quest_poi_points and of the RestedXP and
-- Zygor rows; z is the walkable floor. Lorn's click is his own spell 1256557 (it credits 248039 to its caster). 154883
-- has the same name and cast time and credits nothing: the scouts and Philanas give their credit when it hits them.
-- Estimates: the use of 154883, the poses, the respawn times, the points of the Netherwasp Drones.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup` IN (248000, 248001, 248039);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=605193 AND `SourceId`=1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (248000, 248001, 248039) AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (248000, 248001, 248039, 254402);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(18, 248000, 154883, 0, 0, 47, 0, 91560, 8, 0, '', 0, 'Infected Scout click - Expunging Explorers in progress'),
(18, 248000, 154883, 0, 0, 48, 0, 466347, 0, 1, '', 0, 'Infected Scout click - antidote administered to Philanas'),
(18, 248000, 154883, 0, 0, 48, 0, 462982, 0, 6, '', 1, 'Infected Scout click - scouts not all cured'),
(18, 248001, 154883, 0, 0, 47, 0, 91560, 8, 0, '', 0, 'Infected Philanas click - Expunging Explorers in progress'),
(18, 248001, 154883, 0, 0, 48, 0, 465518, 0, 1, '', 0, 'Infected Philanas click - concoction mixed'),
(18, 248001, 154883, 0, 0, 48, 0, 466347, 0, 0, '', 0, 'Infected Philanas click - antidote not administered'),
(18, 248039, 1256557, 0, 0, 47, 0, 91560, 8, 0, '', 0, 'Riftwalker Lorn click - Expunging Explorers in progress'),
(18, 248039, 1256557, 0, 0, 48, 0, 462982, 0, 6, '', 0, 'Riftwalker Lorn click - scouts cured'),
(18, 248039, 1256557, 0, 0, 48, 0, 468883, 0, 0, '', 0, 'Riftwalker Lorn click - not yet cured'),
(22, 1, 605193, 1, 0, 47, 0, 91560, 8, 0, '', 0, 'Cooking Pot - Expunging Explorers in progress'),
(22, 1, 605193, 1, 0, 48, 0, 465508, 0, 1, '', 0, 'Cooking Pot - Blood Petals mulled'),
(22, 1, 605193, 1, 0, 48, 0, 465517, 0, 1, '', 0, 'Cooking Pot - Livers pulverized'),
(22, 1, 605193, 1, 0, 48, 0, 465518, 0, 0, '', 0, 'Cooking Pot - concoction not yet mixed'),
(32, 5, 248000, 0, 0, 47, 0, 91560, 8, 0, '', 0, 'Infected Scout - visible while Expunging Explorers is in progress'),
(32, 5, 248039, 0, 0, 47, 0, 91560, 8, 0, '', 0, 'Riftwalker Lorn - visible while Expunging Explorers is in progress'),
(32, 5, 248001, 0, 0, 8, 0, 91560, 0, 0, '', 1, 'Infected Philanas - visible until Expunging Explorers is rewarded'),
(32, 5, 248001, 0, 0, 48, 0, 466347, 0, 1, '', 1, 'Infected Philanas - visible until the antidote is administered'),
(32, 5, 254402, 0, 0, 48, 0, 466347, 0, 1, '', 0, 'Scout Philanas - visible once the antidote is administered'),
(32, 5, 254402, 0, 1, 8, 0, 91560, 0, 0, '', 0, 'Scout Philanas - visible once Expunging Explorers is rewarded');

DELETE FROM `creature` WHERE `guid` BETWEEN 99595001 AND 99595029;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99595001, 248000, 2771, 2572.8, 1376.9, -272.26, 2.74, 20, 0, 0),
(99595002, 248000, 2771, 2534.9, 1347.4, -271.81, 4.02, 20, 0, 0),
(99595003, 248000, 2771, 2446.7, 1326, -271.58, 1.2, 20, 0, 0),
(99595004, 248000, 2771, 2378.9, 1376.9, -252.5, 5.9, 20, 0, 0),
(99595005, 248000, 2771, 2446, 1453.2, -257.62, 5.1, 20, 0, 0),
(99595006, 248000, 2771, 2509.1, 1430.8, -266.23, 3.6, 20, 0, 0),
(99595007, 248000, 2771, 2594, 1356, -270.75, 0.6, 20, 0, 0),
(99595008, 248000, 2771, 2571, 1442, -272.51, 4.7, 20, 0, 0),
(99595009, 248000, 2771, 2498, 1274, -273.34, 1.9, 20, 0, 0),
(99595010, 248001, 2771, 2681, 1278, -247.13, 1.25, 30, 0, 0),
(99595011, 248039, 2771, 2674, 1418, -271.53, 0.43, 30, 0, 0),
(99595012, 254402, 2771, 2681, 1278, -247.13, 1.25, 30, 0, 0),
(99595020, 253620, 2771, 2561.3, 1447.1, -272.67, 1.1, 60, 8, 1),
(99595021, 253620, 2771, 2545, 1470, -273.33, 2.6, 60, 8, 1),
(99595022, 253620, 2771, 2590, 1415, -273.41, 4.4, 60, 5, 1),
(99595023, 253620, 2771, 2525, 1395, -271.04, 0.3, 60, 8, 1),
(99595024, 253620, 2771, 2480, 1440, -255.48, 5.2, 60, 8, 1),
(99595025, 253620, 2771, 2610, 1385, -273.32, 3.3, 60, 8, 1),
(99595026, 253620, 2771, 2480, 1350, -271.5, 2.1, 60, 8, 1);

DELETE FROM `creature_queststarter` WHERE `id`=254402;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(254402, 93801);

UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='SmartAI' WHERE `entry` IN (248000, 248001);
UPDATE `creature_template` SET `npcflag`=16777216, `AIName`='' WHERE `entry`=248039;
UPDATE `creature_template` SET `npcflag`=2 WHERE `entry`=254402;
UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000 WHERE `entry`=253620;

-- 64 = stunned (Zygor: "dazed"); stand state 7 = lying.
DELETE FROM `creature_template_addon` WHERE `entry` IN (248000, 248001, 248039);
INSERT INTO `creature_template_addon` (`entry`, `StandState`, `emote`) VALUES
(248000, 0, 64),
(248001, 0, 64),
(248039, 7, 0);

DELETE FROM `gameobject` WHERE `guid`=99595000;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99595000, 605193, 2771, 2684.7, 1284.3, -246.12, 4.016, -0.905939, 0.423409, 10, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=605193;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (248000, 248001, 248039);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(248000, 154883, 1),
(248001, 154883, 1),
(248039, 1256557, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=605193;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (248000, 248001, 248039);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(605193, 1, 0, 0, 64, 1, 56, 253518, 1, 7, 'Blocciniux\'s Cooking Pot - On Use - Give Pathogen Antidote'),
(248000, 0, 0, 1, 8, 154883, 33, 248000, 0, 7, 'Infected Ren\'dorei Scout - On Antidote - Quest Credit'),
(248000, 0, 1, 0, 61, 0, 41, 1000, 20, 1, 'Infected Ren\'dorei Scout - Linked - Despawn And Respawn'),
(248001, 0, 0, 0, 8, 154883, 33, 248001, 0, 7, 'Infected Scout Philanas - On Antidote - Quest Credit');
