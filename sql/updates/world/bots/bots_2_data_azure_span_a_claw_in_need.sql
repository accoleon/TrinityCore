-- A Claw in Need (71095): Venderthvan's option starts the search, and any of the four things on his floor is the artifact.
-- The option carries the guide's option id. Estimates: its text, the places of the four things, and that each of them counts.

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (381948, 381949, 381951, 381952);
DELETE FROM `gameobject` WHERE `guid` IN (99942370, 99942371, 99942372, 99942373);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99942370, 381952, 2444, -2792, 502, 1262.3, 0, 1, 10, 255, 1),
(99942371, 381948, 2444, -2788, 498, 1262.3, 0, 1, 10, 255, 1),
(99942372, 381949, 2444, -2797, 508, 1262.3, 0, 1, 10, 255, 1),
(99942373, 381951, 2444, -2797, 499, 1262.3, 0, 1, 10, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (197201);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(197201, 10197201);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10197201);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10197201, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10197201);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10197201, 107112, 0, 'How can I help you?', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (197201);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (381948, 381949, 381951, 381952);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(197201, 0, 0, 1, 62, 10197201, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Venderthvan - On option - Close gossip'),
(197201, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 197188, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Venderthvan - Linked - Credit'),
(381948, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 197205, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Colorful Scroll - On use - Credit'),
(381949, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 197205, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Gently-Bubbling Potion - On use - Credit'),
(381951, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 197205, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Pretty Jewel - On use - Credit'),
(381952, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 197205, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Stained Book - On use - Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10197201 AND `SourceEntry`=0 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10197201, 0, 0, 0, 9, 0, 71095, 0, 0, 0, '', 'Venderthvan - while the quest is taken'),
(15, 10197201, 0, 0, 0, 48, 0, 431441, 0, 0, 0, '', 'Venderthvan - until credited');
