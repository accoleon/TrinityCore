-- Eversong Woods quests whose credit comes from talking, using, arriving or flying: gossip menus, vendors, the candles
-- of the ritual and the SmartAI that gives each credit. The creatures and chests are in the two migrations before.
-- 57110-57117
-- "Greetings, $n."
-- "Let me browse your goods."
-- Vendors of the reagents
-- Interaction flags: 1 gossip, 2 quest giver, 128 vendor
-- Gossip menus
-- Each quest option shows while its own objective is the open one (47 quest in progress, 48 objective count);
-- Talandra's shows only by the ritual candles, not at her house.
-- The four ritual candles, one entry at each corner. Their own spell credits the player who lights them.
-- SmartAI
-- A timer and not the line of sight event: a player who stands beside him is credited too
-- 1242744 credits its caster; 8 yards is its radius
-- Credits that follow another objective of the same quest.
-- Not What I Ordered: each shipment's item counts the shipment as inspected (1244236).
-- Flowers for Amalthea: the fourth candle gives the extra action button (1258156) whose spell draws the circle; the
-- drawn circle starts the ritual at Talandra.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 57110, 0), (15, 57113, 0), (15, 57114, 0), (15, 57115, 0), (15, 57116, 0), (22, 1, 246679));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(15, 57110, 0, 0, 0, 47, 0, 86637, 8, 0, '', 0, 'Arator - option while Anything but Reprieve is in progress'),
(15, 57113, 0, 0, 0, 47, 0, 92024, 8, 0, '', 0, 'Stained Tool Rack - option while House Call is in progress'),
(15, 57113, 0, 0, 0, 48, 0, 465527, 0, 0, '', 0, 'Stained Tool Rack - option until the first clue is found'),
(15, 57114, 0, 0, 0, 48, 0, 465527, 0, 1, '', 0, 'Suspicious Urn - option after the first clue'),
(15, 57114, 0, 0, 0, 48, 0, 465528, 0, 0, '', 0, 'Suspicious Urn - option until the second clue is found'),
(15, 57115, 0, 0, 0, 48, 0, 465528, 0, 1, '', 0, 'Well-Loved Tome - option after the second clue'),
(15, 57115, 0, 0, 0, 48, 0, 465529, 0, 0, '', 0, 'Well-Loved Tome - option until the final clue is found'),
(15, 57116, 0, 0, 0, 30, 0, 580119, 30, 0, '', 0, 'Talandra Dawnsprite - option by the ritual candles'),
(15, 57116, 0, 0, 0, 48, 0, 465567, 0, 0, '', 0, 'Talandra Dawnsprite - option until she is confronted'),
(22, 1, 246679, 0, 0, 47, 0, 91090, 8, 0, '', 0, 'Persistent Butterfly - flies off while Pesky Pests is in progress'),
(22, 1, 246679, 0, 0, 48, 0, 462850, 0, 10, '', 1, 'Persistent Butterfly - flies off until ten are counted');

DELETE FROM `creature` WHERE `guid` IN (99899400, 99899401);
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99899400, 249436, 6328.67, -3551.59, 16.6452, 0.282669, 300),
(99899401, 249437, 6362.8, -3583.65, 18.3119, 3.0583, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry`=236687;
UPDATE `creature_template` SET `KillCredit1`=239685, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=242433;
UPDATE `creature_template` SET `faction`=190, `BaseAttackTime`=2000, `AIName`='SmartAI' WHERE `entry`=246679;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (249337, 254710);
UPDATE `creature_template` SET `faction`=35, `npcflag`=131 WHERE `entry`=249426;
UPDATE `creature_template` SET `faction`=35, `npcflag`=129 WHERE `entry`=249436;
UPDATE `creature_template` SET `faction`=35, `npcflag`=128 WHERE `entry`=249437;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (253050, 253054);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (242433, 249337, 249426, 249436, 253050, 253054, 254710);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(242433, 57110),
(249337, 57116),
(249426, 57112),
(249436, 57111),
(253050, 57113),
(253054, 57114),
(254710, 57115);

DELETE FROM `gameobject` WHERE `guid` IN (99899200, 99899201, 99899202, 99899203);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99899200, 580119, 5216.72, -2950.12, 98.1068, 0.620736, 0.305409, 0.952221, 300, 255, 1),
(99899201, 581638, 5213.1, -2952.72, 98.1066, 0.620736, 0.305409, 0.952221, 300, 255, 1),
(99899202, 581639, 5210.94, -2949.71, 98.107, 0.620736, 0.305409, 0.952221, 300, 255, 1),
(99899203, 581640, 5214.53, -2947.14, 98.1067, 0.620736, 0.305409, 0.952221, 300, 255, 1);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (57110, 57111, 57112, 57113, 57114, 57115, 57116);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(57110, 1),
(57111, 1),
(57112, 1),
(57113, 1),
(57114, 1),
(57115, 1),
(57116, 1);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (57110, 57111, 57112, 57113, 57114, 57115, 57116);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Flags`) VALUES
(57110, 133784, 0, 0, 'Let\'s contact Silvermoon.', 0, 1),
(57111, 136321, 0, 1, 'Let me browse your goods.', 2823, 0),
(57112, 136323, 0, 1, 'Let me browse your goods.', 2823, 0),
(57113, 136353, 0, 0, 'Something is watching you.', 0, 1),
(57114, 136354, 0, 0, 'Something is watching you.', 0, 1),
(57115, 136355, 0, 0, 'Something is watching you.', 0, 1),
(57116, 136372, 0, 0, 'Very well.', 0, 1);

DELETE FROM `npc_vendor` WHERE `entry` IN (249426, 249436, 249437);
INSERT INTO `npc_vendor` (`entry`, `item`, `ExtendedCost`, `type`, `IgnoreFiltering`) VALUES
(249426, 254282, 0, 1, 1),
(249436, 254280, 0, 1, 1),
(249437, 254281, 0, 1, 1);

DELETE FROM `quest_template_addon` WHERE `ID` IN (91493, 92025);
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(91493, 'SmartQuest'),
(92025, 'SmartQuest');

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((91493, 5), (92025, 5), (236687, 0), (242433, 0), (246679, 0), (249337, 0), (253050, 0), (253054, 0), (254710, 0), (24933700, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(91493, 5, 0, 0, 48, 463127, 0, 0, 0, 0, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - First Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 1, 0, 48, 463128, 0, 0, 0, 0, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Second Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 2, 0, 48, 463129, 0, 0, 0, 0, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Third Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 3, 0, 48, 463130, 0, 0, 0, 0, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Fourth Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 4, 0, 48, 463131, 0, 0, 0, 0, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Fifth Shipment Searched - Credit Shipment Inspected'),
(92025, 5, 0, 0, 48, 465570, 0, 0, 0, 0, 134, 1258156, 2, 7, 0, 0, 'Flowers for Amalthea - Candles Lit - Give Inscribe Ritual Circle'),
(92025, 5, 1, 0, 48, 465586, 0, 0, 0, 0, 80, 24933700, 2, 19, 249337, 50, 'Flowers for Amalthea - Circle Drawn - Talandra Starts The Ritual'),
(236687, 0, 0, 0, 60, 0, 0, 2000, 2000, 0, 33, 236687, 0, 18, 12, 0, 'Magister Umbric - Every 2 Seconds - Credit Umbric Found To Players Within 12 Yards'),
(242433, 0, 0, 1, 62, 57110, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Arator - On Gossip Select - Close Gossip'),
(242433, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 239685, 0, 7, 0, 0, 'Arator - Linked - Credit Silvermoon Contacted'),
(246679, 0, 0, 1, 10, 2, 8, 0, 0, 1, 134, 1242744, 2, 7, 0, 0, 'Persistent Butterfly - Player Within 8 Yards - Player Casts The Flown Off Credit'),
(246679, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 500, 30, 1, 0, 0, 'Persistent Butterfly - Linked - Despawn And Respawn'),
(249337, 0, 0, 1, 62, 57116, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Talandra Dawnsprite - On Gossip Select - Close Gossip'),
(249337, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 253145, 0, 7, 0, 0, 'Talandra Dawnsprite - Linked - Credit Talandra Confronted'),
(253050, 0, 0, 1, 62, 57113, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Stained Tool Rack - On Gossip Select - Close Gossip'),
(253050, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 253050, 0, 7, 0, 0, 'Stained Tool Rack - Linked - Credit First Clue'),
(253054, 0, 0, 1, 62, 57114, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Suspicious Urn - On Gossip Select - Close Gossip'),
(253054, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 253054, 0, 7, 0, 0, 'Suspicious Urn - Linked - Credit Second Clue'),
(254710, 0, 0, 1, 62, 57115, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Well-Loved Tome - On Gossip Select - Close Gossip'),
(254710, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 254710, 0, 7, 0, 0, 'Well-Loved Tome - Linked - Credit Final Clue'),
(24933700, 9, 0, 0, 0, 8000, 8000, 0, 0, 0, 33, 253441, 0, 18, 30, 0, 'Talandra Dawnsprite - Ritual - Credit Ritual Observed To Players Within 30 Yards');
