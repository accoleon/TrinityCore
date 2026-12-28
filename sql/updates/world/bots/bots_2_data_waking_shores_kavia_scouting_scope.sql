-- Best Plans and Intentions (66048), Talonstalker Kavia on the cliff west of the Obsidian Bulwark.
-- Objective 427191 (hidden, kill credit 189532) is credited by Kavia's gossip option 54996 "What have you observed?"
-- of menu 28215. The Scouting Scope (376824) is a spellcaster whose PlayerCondition 98497 requires quest 66048 in
-- the log and objective 427191 complete; its spell 309772 gives kill credit 189507, objective 427170
-- "Talonstalker Kavia consulted".
-- Positions from the LoreWalker TDB (creature 40143092, gameobject 710000000736). Adapted, not copied:
-- LoreWalker spawns entry 190899 at the cliff; the quest's credit entry and the guide's talk target are 189507,
-- which is spawned here instead (190899 stays the Kavia of the later Waking Shores spawns);
-- guids 99467009 and 99470028, which no other migration uses; VerifiedBuild 0.
-- Talonstalker Kavia
-- Scouting Scope
-- Kavia offers gossip menu 28215 (LoreWalker menu and npc_text 724007, broadcast text 221041).
-- The option shows while Best Plans and Intentions is in the quest log and incomplete.
-- Fao the Relentless: objective 427847 (hidden, kill credit 190557) is credited by his gossip option 55311
-- "Might we review the battle plans?" of menu 28010; objective 427169 "Fao the Relentless consulted" (kill credit
-- 186331) by using the Blacktalon Battle Plans (377111) in his tent, whose spell 372265 forces Review Battle Plan
-- 372271, a dummy effect; the kill credit is Review Battle Plan 372292, cast by the user. The plans' position is the LoreWalker TDB's (gameobject 710000000733), guid 99470029.
-- Blacktalon Battle Plans

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28215 AND `SourceEntry` IN (0, 1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28215, 0, 0, 0, 47, 0, 66048, 8, 0, '', 'Talonstalker Kavia - show gossip option 54996 while quest 66048 is incomplete'),
(15, 28215, 1, 0, 0, 47, 0, 66780, 8, 0, '', 'Talonstalker Kavia - show gossip option 55354 while quest 66780 is incomplete'),
(15, 28215, 1, 0, 0, 48, 0, 428079, 0, 0, '', 'Talonstalker Kavia - credit 190846 not given');

DELETE FROM `creature` WHERE `guid`=99467009;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99467009, 189507, 2444, 13644, 13739, 1685.94, 1279.44, 186.549, 4.05344, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=189507;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=189507;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(189507, 28215);

DELETE FROM `gameobject` WHERE `guid` IN (99470028, 99470029);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470028, 376824, 2444, 13644, 13739, 1684.46, 1287.25, 185.783, 4.39517, -0.809916, 0.586545, 7200, 255, 1),
(99470029, 377111, 2444, 13644, 13739, 1858.16, 1272.15, 189.744, 5.6509, -0.310905, 0.950441, 7200, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=377111;

DELETE FROM `gossip_menu` WHERE `MenuID`=28215;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(28215, 724007);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=28215;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `BoxText`) VALUES
(28215, 54996, 0, 'What have you observed?', ''),
(28215, 55354, 1, 'What can you tell me about Wrathion?', '');

DELETE FROM `npc_text` WHERE `ID`=724007;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(724007, 1, 221041);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((186331, 0), (189507, 0), (377111, 1));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(186331, 0, 0, 1, 62, 28010, 33, 190557, 0, 7, 'Fao the Relentless - On gossip option 0 of menu 28010 selected - Give kill credit Kill Credit (190557)'),
(186331, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Fao the Relentless - Linked - Close gossip'),
(189507, 0, 0, 1, 62, 28215, 33, 189532, 0, 7, 'Talonstalker Kavia - On gossip option 0 of menu 28215 selected - Give kill credit Kill Credit (189532)'),
(189507, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Talonstalker Kavia - Linked - Close gossip'),
(377111, 1, 0, 0, 64, 0, 85, 372292, 2, 7, 'Blacktalon Battle Plans - On use - Invoker casts Review Battle Plan (372292), kill credit Fao the Relentless (186331)');
