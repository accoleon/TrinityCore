-- Crafters Needed (93723): Mar'nah stands beside Captain Flaresworn; talking to her is the objective.
-- Her point: Wowhead and the RestedXP guide. Her menu id is not known.

DELETE FROM `creature` WHERE `guid` IN (99412001);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412001, 243279, 0, 8733.5, -4598, 18.99, 0.4, 300);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=243279;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (243279);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(243279, 10243279);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10243279);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10243279, 16777215);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (243279);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(243279, 0, 0, 0, 64, 0, 0, 153, 0, 0, 7, 0, 0, 'Mar\'nah - On Gossip Hello - Credit Talk To Objective');
