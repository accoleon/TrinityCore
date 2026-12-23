-- For The Love of Others (66503): Noriko the All-Remembering (183543) sends the player to the top of the crumbled tower.
-- The option credits the hidden talk-to objective on Noriko and "Talk to Noriko" (Kill Credit: Tower Teleport 190253),
-- then the player casts Tower Teleport (389456). The sequenced "Investigate the Ancient Remains" objective stays
-- locked until the hidden talk-to objective (Order 0) is complete.
-- The option shows while For The Love of Others is in the quest log and not complete.
-- Tower Teleport lands on the top floor of the crumbled tower, beside the Ancient Remains.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=27585 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 27585, 0, 0, 0, 47, 0, 66503, 8, 0, '', 'Noriko the All-Remembering - show tower option while For The Love of Others is incomplete');

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=183543;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=183543;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(183543, 27585);

DELETE FROM `gossip_menu` WHERE `MenuID`=27585;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(27585, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=27585;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(27585, 54965, 0, 'Can you send me to the top of the tower?');

DELETE FROM `smart_scripts` WHERE `entryorguid`=183543 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(183543, 0, 0, 1, 62, 27585, 153, 0, 0, 7, 'Noriko the All-Remembering - On gossip option select - Credit talk-to objective'),
(183543, 0, 1, 2, 61, 0, 33, 190253, 0, 7, 'Noriko the All-Remembering - On link - Kill credit Tower Teleport (190253)'),
(183543, 0, 2, 3, 61, 0, 72, 0, 0, 7, 'Noriko the All-Remembering - On link - Close gossip'),
(183543, 0, 3, 0, 61, 0, 134, 389456, 2, 7, 'Noriko the All-Remembering - On link - Invoker cast Tower Teleport');

DELETE FROM `spell_target_position` WHERE `ID`=389456;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(389456, 0, 0, 2444, -3853.64, 357.47, 803.53, 4.076);
