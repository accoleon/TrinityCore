-- Obsidian Oathstone (gameobject 376917, quest 66049): the template has no spawn. Its spell 386796 triggers 372812,
-- which gives kill credit 189806 (objective 427311), so the spawn alone completes the objective.
-- Position: Wowhead 27.62,63.33 on UiMap 2022 converted through UiMapAssignment (Region1 52.084,-3325; Region2 5372.916,4656.25).

DELETE FROM `gameobject` WHERE `guid`=99470030;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470030, 376917, 2444, 2003, 2451.9, 176.4, 1, 300, 255, 1);

-- Wrathion 187045 beside it answers "Is that the Oathstone?" (the guides' option 55423) with the talk's credit 190684 and the hidden 198188.
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=187045;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(187045, 10187045);
DELETE FROM `gossip_menu` WHERE `MenuID`=10187045;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10187045, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10187045;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10187045, 55423, 0, 'Is that the Oathstone?', 1);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=187045 AND `id` IN (10, 11, 12);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(187045, 0, 10, 11, 62, 10187045, 72, 0, 7, 'Wrathion - On option - Close gossip'),
(187045, 0, 11, 12, 61, 0, 33, 190684, 7, 'Wrathion - Linked - Credit the talk at the Oathstone'),
(187045, 0, 12, 0, 61, 0, 33, 198188, 7, 'Wrathion - Linked - Credit the hidden talk');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10187045 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10187045, 0, 0, 0, 48, 0, 423820, 0, 0, '', 'Wrathion - while Speak with Wrathion at the Oathstone is open');
