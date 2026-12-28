-- Expeditionary Coordination 65443 and The Dark Talons 72256 (Horde, Orgrimmar):
-- * Pathfinder Tacha 184796, Boss Magor 184787, Cataloger Coralie 184795 and Kodethi 198442 stand where the guides send the
--   player and offer the gossip option whose GossipOptionID and text both guides record; selecting it gives the
--   quest's kill credit (184782 explorers, 184781 artisans, 184780 scholars, 198440 orders delivered).
-- * Scalecommander Cindrethresh 184786 beside the 65443 giver starts 72256, as both guides have it.
-- The heights are the floor at the guides' points; the facings are chosen, no capture has these spawns.

DELETE FROM `creature` WHERE `guid` IN (99876000, 99876001, 99876002, 99876003);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99876000, 184796, 1, 14, 1349, -4818, 32.34, 4.6, 120),
(99876001, 184787, 1, 14, 1398, -4880, 11.34, 3.1, 120),
(99876002, 184795, 1, 14, 1342, -4922, 9.3, 1, 120),
(99876003, 198442, 1, 14, 1461, -4825, 28.91, 3.1, 120);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (184796, 184787, 184795, 198442);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (184796, 184787, 184795, 198442);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(184796, 9876000),
(184787, 9876001),
(184795, 9876002),
(198442, 9876003);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (9876000, 9876001, 9876002, 9876003);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(9876000, 68),
(9876001, 68),
(9876002, 68),
(9876003, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (9876000, 9876001, 9876002, 9876003);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(9876000, 53882, 0, 'We need explorers for an expedition to the Dragon Isles. Will you join us?'),
(9876001, 53883, 0, 'We need artisans for an expedition to the Dragon Isles. Will you join us?'),
(9876002, 54035, 0, 'We need scholars for an expedition to the Dragon Isles. Will you join us?'),
(9876003, 107450, 0, 'Scalecommander Cindrethresh would like you to meet her at the zeppelin tower.');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (9876000, 9876001, 9876002, 9876003);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 9876000, 0, 0, 0, 47, 0, 65443, 8, 0, '', 'Gossip option 53882: quest 65443 incomplete'),
(15, 9876000, 0, 0, 0, 48, 0, 422989, 0, 0, '', 'Gossip option 53882: credit 184782 not given'),
(15, 9876001, 0, 0, 0, 47, 0, 65443, 8, 0, '', 'Gossip option 53883: quest 65443 incomplete'),
(15, 9876001, 0, 0, 0, 48, 0, 422988, 0, 0, '', 'Gossip option 53883: credit 184781 not given'),
(15, 9876002, 0, 0, 0, 47, 0, 65443, 8, 0, '', 'Gossip option 54035: quest 65443 incomplete'),
(15, 9876002, 0, 0, 0, 48, 0, 422987, 0, 0, '', 'Gossip option 54035: credit 184780 not given'),
(15, 9876003, 0, 0, 0, 47, 0, 72256, 8, 0, '', 'Gossip option 107450: quest 72256 incomplete'),
(15, 9876003, 0, 0, 0, 48, 0, 431829, 0, 0, '', 'Gossip option 107450: credit 198440 not given');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (184796, 184787, 184795, 198442);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `comment`) VALUES
(184796, 0, 0, 1, 62, 9876000, 0, 33, 184782, 0, 0, 7, 0, 'On gossip option 53882 selected - credit 184782 to the invoker'),
(184796, 0, 1, 0, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip'),
(184787, 0, 0, 1, 62, 9876001, 0, 33, 184781, 0, 0, 7, 0, 'On gossip option 53883 selected - credit 184781 to the invoker'),
(184787, 0, 1, 0, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip'),
(184795, 0, 0, 1, 62, 9876002, 0, 33, 184780, 0, 0, 7, 0, 'On gossip option 54035 selected - credit 184780 to the invoker'),
(184795, 0, 1, 0, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip'),
(198442, 0, 0, 1, 62, 9876003, 0, 33, 198440, 0, 0, 7, 0, 'On gossip option 107450 selected - credit 198440 to the invoker'),
(198442, 0, 1, 0, 61, 0, 0, 72, 0, 0, 0, 7, 0, 'Linked - close gossip');

DELETE FROM `creature_queststarter` WHERE `id`=184786 AND `quest`=72256;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(184786, 72256);

-- Whispers on the Winds 65439: Archmage Khadgar 193450 stands on the Orgrimmar zeppelin tower where both guides send a Horde
-- player, starts the quest and offers the guides' option 55626 (credit 193469, in the file that owns his SmartAI rows).
-- His other spawn is the Stormwind harbor's, in the Alliance's phase. The height is the floor's; the facing is chosen.
DELETE FROM `creature` WHERE `guid`=99876004;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99876004, 193450, 1, 14, 1364.2, -4919.3, 61.8, 2.2, 120);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=28626 AND `OptionID`=1;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(28626, 55626, 1, '<Ask Khadgar what happened.>');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28626 AND `SourceEntry`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28626, 1, 0, 0, 47, 0, 65439, 8, 0, '', 'Khadgar: option 55626 while quest 65439 is incomplete');
