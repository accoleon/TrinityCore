-- To Be Changed (91546): the Ghostflower Tea (586733), once the Sunfruit was added to it, is tasted by a click: Skip Tea (1259447) credits it
-- (249486).
-- Estimate: the click. At retail the tea opens a gossip whose option 135212 ("Regrets.") gives the credit; no data has that menu.

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=586733;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=586733 AND `SourceId`=1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 586733, 1, 0, 47, 0, 91546, 8, 0, 0, '', 'Ghostflower Tea - tasted while To Be Changed is in progress'),
(22, 1, 586733, 1, 0, 48, 0, 464131, 0, 1, 0, '', 'Ghostflower Tea - tasted once the Sunfruit was added'),
(22, 1, 586733, 1, 0, 48, 0, 464086, 0, 0, 0, '', 'Ghostflower Tea - tasted until it is credited');

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=586733;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(586733, 1, 0, 0, 64, 0, 0, 0, 0, 0, 0, 134, 1259447, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Ghostflower Tea - On use - Credit 249486');
