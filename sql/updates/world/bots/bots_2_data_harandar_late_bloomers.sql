-- Late Bloomers (90537): the dead fungarian beside the missing caravan. Looking at it is the quest's talk objective.
-- Sources: the point (Wowhead), its broadcast text (the client's, the one about a fungarian's wounds and decay).
-- Estimates: the orientation, that the text is this creature's, the height (the navmesh floor).

DELETE FROM `creature` WHERE `guid`=99862002;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99862002, 245022, 2694, 15355, 911.7, -101.3, 1184.11, 4.5, 300);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=245022;

DELETE FROM `creature_template_addon` WHERE `entry`=245022;
INSERT INTO `creature_template_addon` (`entry`, `StandState`) VALUES
(245022, 7);

DELETE FROM `npc_text` WHERE `ID`=290593;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(290593, 1, 290593);

DELETE FROM `gossip_menu` WHERE `MenuID`=10245022;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10245022, 290593);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=245022;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(245022, 10245022);

DELETE FROM `smart_scripts` WHERE `entryorguid`=245022 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `event_type`, `action_type`, `target_type`, `comment`) VALUES
(245022, 0, 0, 64, 153, 7, 'Decaying Sporeguard - On gossip hello - Talk credit to the invoker');
