-- Meet at the Sunwell (86837): Arator in the Bazaar, asked to meet Faol at the Sunwell. The credit comes with the second option.
-- Sources: the point (Wowhead, the quest's map point and both guides), the first menu (nokreb), both options (Zygor and
-- RestedXP) and the text of the first, the broadcast texts (the client's; their order from a Wowhead comment).
-- Estimates: the orientation, the second menu's id. He stays where he is: his walk away is an optional hidden objective.

DELETE FROM `creature` WHERE `guid`=99862001;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99862001, 244644, 0, 8642.7, -4606.4, 22.14, 1.6, 300);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=244644;

DELETE FROM `npc_text` WHERE `ID` IN (290090, 290092);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(290090, 1, 290090),
(290092, 1, 290092);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (39304, 10244644);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(39304, 290090),
(10244644, 290092);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=244644;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(244644, 39304);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (39304, 10244644);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(39304, 133853, 0, 'Alonsus Faol asks that we meet him at the Sunwell.', 1, 10244644),
(10244644, 133856, 0, 'Let''s go.', 1, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup` IN (39304, 10244644);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(15, 39304, 0, 47, 86837, 8, 'Arator - option shown while Meet at the Sunwell is incomplete'),
(15, 10244644, 0, 47, 86837, 8, 'Arator - option shown while Meet at the Sunwell is incomplete');

DELETE FROM `smart_scripts` WHERE `entryorguid`=244644 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(244644, 0, 0, 1, 62, 10244644, 0, 72, 0, 7, 'Arator - On option Let''s go - Close gossip'),
(244644, 0, 1, 0, 61, 0, 0, 33, 244644, 7, 'Arator - On link - Credit the invoker');
