-- Eversong Woods: How to Train Your Protege: the protege choice and the recommendation.
-- Each giver stands friendly with a gossip option shown while the quest is incomplete and the objective before it is
-- at the required progress. Picking the option gives the speaker's kill credit and closes the gossip.
-- An option shows while the quest is incomplete and the objectives stand where that step of the quest expects them.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (245192, 245285);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 245192, 0, 0, 0, 47, 0, 91301, 8, 0, '', 'Protege choice - quest incomplete'),
(15, 245192, 0, 0, 0, 48, 0, 462431, 0, 0, '', 'Protege choice - choice not yet made'),
(15, 245285, 0, 0, 0, 47, 0, 91301, 8, 0, '', 'Recommendation - quest incomplete'),
(15, 245285, 0, 0, 0, 48, 0, 462431, 0, 1, '', 'Recommendation - choice made'),
(15, 245285, 0, 0, 0, 48, 0, 462846, 0, 0, '', 'Recommendation - not yet submitted');

UPDATE `creature_template` SET `KillCredit1`=245239, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=245192;
UPDATE `creature_template` SET `KillCredit1`=247266, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=245285;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (245192, 245285);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(245192, 245192),
(245285, 245285);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (245192, 245285);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(245192, 68),
(245285, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (245192, 245285);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(245192, 134090, 0, '<Pick the one that showed the most courage.>'),
(245285, 134484, 0, '<Give Recommendation.>');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (245192, 245285);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(245192, 0, 0, 1, 62, 245192, 33, 245239, 7, 'Protege choice - On gossip option select - Kill credit to invoker'),
(245192, 0, 1, 0, 61, 0, 72, 0, 7, 'Protege choice - On link - Close gossip'),
(245285, 0, 0, 1, 62, 245285, 33, 247266, 7, 'Recommendation - On gossip option select - Kill credit to invoker'),
(245285, 0, 1, 0, 61, 0, 72, 0, 7, 'Recommendation - On link - Close gossip');
