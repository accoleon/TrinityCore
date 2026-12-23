-- Eversong Woods quests whose credit comes from talking, using, arriving or flying: gossip menus, vendors, the candles
-- of the ritual and the SmartAI that gives each credit. The creatures and chests are in the two migrations before.

SET @MENU := 57110;            -- 57110-57117
SET @NPCTEXT := 1;             -- "Greetings, $n."
SET @BROWSE := 2823;           -- "Let me browse your goods."

SET @ARATOR := 242433;
SET @VEHN := 249436;
SET @NARA := 249437;
SET @LIMIEN := 249426;
SET @RACK := 253050;
SET @URN := 253054;
SET @TOME := 254710;
SET @TALANDRA := 249337;
SET @UMBRIC := 236687;
SET @BUTTERFLY := 246679;

SET @CGUID := 99899400;
SET @OGUID := 99899200;

-- Vendors of the reagents
DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID AND @CGUID+1;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID+0, @VEHN, 0, '0', 0, 0, -1, 0, 0, 6328.67, -3551.59, 16.6452, 0.282669, 300, 0, 0, 0, 0),
(@CGUID+1, @NARA, 0, '0', 0, 0, -1, 0, 0, 6362.8, -3583.65, 18.3119, 3.0583, 300, 0, 0, 0, 0);

DELETE FROM `npc_vendor` WHERE (`entry`, `item`) IN ((@VEHN, 254280), (@NARA, 254281), (@LIMIEN, 254282));
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`, `PlayerConditionID`, `IgnoreFiltering`, `VerifiedBuild`) VALUES
(@VEHN, 0, 254280, 0, 0, 0, 1, 0, 1, 0),
(@NARA, 0, 254281, 0, 0, 0, 1, 0, 1, 0),
(@LIMIEN, 0, 254282, 0, 0, 0, 1, 0, 1, 0);

-- Interaction flags: 1 gossip, 2 quest giver, 128 vendor
UPDATE `creature_template` SET `npcflag` = 3 WHERE `entry` IN (@ARATOR, @TOME, @TALANDRA);
UPDATE `creature_template` SET `npcflag` = 1 WHERE `entry` IN (@RACK, @URN);
UPDATE `creature_template` SET `npcflag` = 129 WHERE `entry` = @VEHN;
UPDATE `creature_template` SET `npcflag` = 128 WHERE `entry` = @NARA;
UPDATE `creature_template` SET `npcflag` = 131 WHERE `entry` = @LIMIEN;

-- Gossip menus
DELETE FROM `gossip_menu` WHERE `MenuID` BETWEEN @MENU AND @MENU+6;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU+0, @NPCTEXT, 0),
(@MENU+1, @NPCTEXT, 0),
(@MENU+2, @NPCTEXT, 0),
(@MENU+3, @NPCTEXT, 0),
(@MENU+4, @NPCTEXT, 0),
(@MENU+5, @NPCTEXT, 0),
(@MENU+6, @NPCTEXT, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (@ARATOR, @VEHN, @LIMIEN, @RACK, @URN, @TOME, @TALANDRA);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@ARATOR, @MENU+0, 0),
(@VEHN, @MENU+1, 0),
(@LIMIEN, @MENU+2, 0),
(@RACK, @MENU+3, 0),
(@URN, @MENU+4, 0),
(@TOME, @MENU+5, 0),
(@TALANDRA, @MENU+6, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` BETWEEN @MENU AND @MENU+6;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Flags`, `VerifiedBuild`) VALUES
(@MENU+0, 133784, 0, 0, 'Let''s contact Silvermoon.', 0, 1, 0),
(@MENU+1, 136321, 0, 1, 'Let me browse your goods.', @BROWSE, 0, 0),
(@MENU+2, 136323, 0, 1, 'Let me browse your goods.', @BROWSE, 0, 0),
(@MENU+3, 136353, 0, 0, 'Something is watching you.', 0, 1, 0),
(@MENU+4, 136354, 0, 0, 'Something is watching you.', 0, 1, 0),
(@MENU+5, 136355, 0, 0, 'Something is watching you.', 0, 1, 0),
(@MENU+6, 136372, 0, 0, 'Very well.', 0, 1, 0);

-- Each quest option shows while its own objective is the open one (47 quest in progress, 48 objective count);
-- Talandra's shows only by the ritual candles, not at her house.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` BETWEEN @MENU AND @MENU+6;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, @MENU+0, 0, 0, 0, 47, 0, 86637, 8, 0, 0, 'Arator - option while Anything but Reprieve is in progress'),
(15, @MENU+3, 0, 0, 0, 47, 0, 92024, 8, 0, 0, 'Stained Tool Rack - option while House Call is in progress'),
(15, @MENU+3, 0, 0, 0, 48, 0, 465527, 0, 0, 0, 'Stained Tool Rack - option until the first clue is found'),
(15, @MENU+4, 0, 0, 0, 48, 0, 465527, 0, 1, 0, 'Suspicious Urn - option after the first clue'),
(15, @MENU+4, 0, 0, 0, 48, 0, 465528, 0, 0, 0, 'Suspicious Urn - option until the second clue is found'),
(15, @MENU+5, 0, 0, 0, 48, 0, 465528, 0, 1, 0, 'Well-Loved Tome - option after the second clue'),
(15, @MENU+5, 0, 0, 0, 48, 0, 465529, 0, 0, 0, 'Well-Loved Tome - option until the final clue is found'),
(15, @MENU+6, 0, 0, 0, 48, 0, 465567, 0, 0, 0, 'Talandra Dawnsprite - option until she is confronted'),
(15, @MENU+6, 0, 0, 0, 30, 0, 580119, 30, 0, 0, 'Talandra Dawnsprite - option by the ritual candles');

-- The four ritual candles, one entry at each corner. Their own spell credits the player who lights them.
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID AND @OGUID+3;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `VerifiedBuild`) VALUES
(@OGUID+0, 580119, 0, '0', 0, 0, -1, 5216.72, -2950.12, 98.1068, 0.620736, 0, 0, 0.305409, 0.952221, 300, 255, 1, 0),
(@OGUID+1, 581638, 0, '0', 0, 0, -1, 5213.1, -2952.72, 98.1066, 0.620736, 0, 0, 0.305409, 0.952221, 300, 255, 1, 0),
(@OGUID+2, 581639, 0, '0', 0, 0, -1, 5210.94, -2949.71, 98.107, 0.620736, 0, 0, 0.305409, 0.952221, 300, 255, 1, 0),
(@OGUID+3, 581640, 0, '0', 0, 0, -1, 5214.53, -2947.14, 98.1067, 0.620736, 0, 0, 0.305409, 0.952221, 300, 255, 1, 0);

-- SmartAI
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (@ARATOR, @RACK, @URN, @TOME, @TALANDRA, @UMBRIC, @BUTTERFLY);
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (@ARATOR, @RACK, @URN, @TOME, @TALANDRA, @UMBRIC, @BUTTERFLY);
DELETE FROM `smart_scripts` WHERE `source_type` = 9 AND `entryorguid` = @TALANDRA*100;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(@ARATOR, 0, 0, 1, 62, 100, @MENU+0, 0, 0, 0, 0, 72, 0, 0, 7, 0, 'Arator - On Gossip Select - Close Gossip'),
(@ARATOR, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 33, 239685, 0, 7, 0, 'Arator - Linked - Credit Silvermoon Contacted'),
(@RACK, 0, 0, 1, 62, 100, @MENU+3, 0, 0, 0, 0, 72, 0, 0, 7, 0, 'Stained Tool Rack - On Gossip Select - Close Gossip'),
(@RACK, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 33, @RACK, 0, 7, 0, 'Stained Tool Rack - Linked - Credit First Clue'),
(@URN, 0, 0, 1, 62, 100, @MENU+4, 0, 0, 0, 0, 72, 0, 0, 7, 0, 'Suspicious Urn - On Gossip Select - Close Gossip'),
(@URN, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 33, @URN, 0, 7, 0, 'Suspicious Urn - Linked - Credit Second Clue'),
(@TOME, 0, 0, 1, 62, 100, @MENU+5, 0, 0, 0, 0, 72, 0, 0, 7, 0, 'Well-Loved Tome - On Gossip Select - Close Gossip'),
(@TOME, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 33, @TOME, 0, 7, 0, 'Well-Loved Tome - Linked - Credit Final Clue'),
(@TALANDRA, 0, 0, 1, 62, 100, @MENU+6, 0, 0, 0, 0, 72, 0, 0, 7, 0, 'Talandra Dawnsprite - On Gossip Select - Close Gossip'),
(@TALANDRA, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 33, 253145, 0, 7, 0, 'Talandra Dawnsprite - Linked - Credit Talandra Confronted'),
-- A timer and not the line of sight event: a player who stands beside him is credited too
(@UMBRIC, 0, 0, 0, 60, 100, 0, 0, 2000, 2000, 0, 33, @UMBRIC, 0, 18, 12, 'Magister Umbric - Every 2 Seconds - Credit Umbric Found To Players Within 12 Yards'),
-- 8 yards is the radius of the client's spell for flying through them, 1242744
(@BUTTERFLY, 0, 0, 1, 10, 100, 2, 8, 0, 0, 1, 33, @BUTTERFLY, 0, 7, 0, 'Persistent Butterfly - Player Within 8 Yards - Credit Butterfly Flown Off'),
(@BUTTERFLY, 0, 1, 0, 61, 100, 0, 0, 0, 0, 0, 41, 500, 30, 1, 0, 'Persistent Butterfly - Linked - Despawn And Respawn'),
(@TALANDRA*100, 9, 0, 0, 0, 100, 8000, 8000, 0, 0, 0, 33, 253441, 0, 18, 30, 'Talandra Dawnsprite - Ritual - Credit Ritual Observed To Players Within 30 Yards');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = @BUTTERFLY AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, @BUTTERFLY, 0, 0, 47, 0, 91090, 8, 0, 0, 'Persistent Butterfly - flies off while Pesky Pests is in progress'),
(22, 1, @BUTTERFLY, 0, 0, 48, 0, 462850, 0, 10, 1, 'Persistent Butterfly - flies off until ten are counted');

-- Credits that follow another objective of the same quest.
-- Not What I Ordered: each shipment's item counts the shipment as inspected (1244236).
-- Flowers for Amalthea: the fourth candle gives the extra action button (1258156) whose spell draws the circle; the
-- drawn circle starts the ritual at Talandra.
INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (91493), (92025);
UPDATE `quest_template_addon` SET `ScriptName` = 'SmartQuest' WHERE `ID` IN (91493, 92025);
DELETE FROM `smart_scripts` WHERE `source_type` = 5 AND `entryorguid` IN (91493, 92025);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_chance`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(91493, 5, 0, 0, 48, 100, 463127, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - First Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 1, 0, 48, 100, 463128, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Second Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 2, 0, 48, 100, 463129, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Third Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 3, 0, 48, 100, 463130, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Fourth Shipment Searched - Credit Shipment Inspected'),
(91493, 5, 4, 0, 48, 100, 463131, 134, 1244236, 2, 7, 0, 0, 'Not What I Ordered - Fifth Shipment Searched - Credit Shipment Inspected'),
(92025, 5, 0, 0, 48, 100, 465570, 134, 1258156, 2, 7, 0, 0, 'Flowers for Amalthea - Candles Lit - Give Inscribe Ritual Circle'),
(92025, 5, 1, 0, 48, 100, 465586, 80, @TALANDRA*100, 2, 19, @TALANDRA, 50, 'Flowers for Amalthea - Circle Drawn - Talandra Starts The Ritual');
