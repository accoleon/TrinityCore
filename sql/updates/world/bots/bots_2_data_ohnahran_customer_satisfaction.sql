-- Customer Satisfaction (69981): each customer answers by an option, Eznuu is found as an object that holds his item, and Azley takes the report.
-- Options whose menu the world data lacks carry the guides' option ids. Estimates: the options' texts.

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (193778, 193780);
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=193108;
UPDATE `gameobject_template` SET `Data1`=378862 WHERE `entry`=378862;

DELETE FROM `gameobject_loot_template` WHERE `Entry`=378862;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(378862, 0, 198091, 1, 'Eznuu');

DELETE FROM `creature` WHERE `guid` IN (99994480);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99994480, 193778, 2444, -2671.3, 1169.7, 556.8, 1.5, 60);

DELETE FROM `gameobject` WHERE `guid` IN (99942360);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99942360, 378862, 2444, -2663.7, 1744, 604.9, 0, 1, 20, 255, 1);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (193108, 193778, 193780);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(193108, 10193108),
(193778, 10193778),
(193780, 10193780);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10193108, 10193778, 10193780);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10193108, 16777215),
(10193778, 16777215),
(10193780, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10193108, 10193778, 10193780);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10193108, 55602, 0, 'I have spoken with your customers.', 1),
(10193778, 55653, 0, 'Are you satisfied with your recrafting order?', 1),
(10193780, 55648, 0, 'Are you satisfied with your recrafting order?', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (193108, 193778, 193780);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(193778, 0, 0, 1, 62, 10193778, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Bree''jo - On option - Close gossip'),
(193778, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 193778, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Bree''jo - Linked - Credit'),
(193780, 0, 0, 1, 62, 10193780, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Duncan Ironeye - On option - Close gossip'),
(193780, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 193780, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Duncan Ironeye - Linked - Credit'),
(193108, 0, 0, 1, 62, 10193108, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Azley - On option - Close gossip'),
(193108, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 193108, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Azley - Linked - Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10193108 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10193778 AND `SourceEntry`=0 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10193780 AND `SourceEntry`=0 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10193108, 0, 0, 0, 9, 0, 69981, 0, 0, 0, '', 'Azley - while the quest is taken'),
(15, 10193108, 0, 0, 0, 48, 0, 429663, 0, 1, 0, '', 'Azley - once every customer is found'),
(15, 10193108, 0, 0, 0, 48, 0, 429664, 0, 1, 0, '', 'Azley - once every customer is found'),
(15, 10193108, 0, 0, 0, 48, 0, 429665, 0, 1, 0, '', 'Azley - once every customer is found'),
(15, 10193108, 0, 0, 0, 48, 0, 429978, 0, 0, 0, '', 'Azley - until credited'),
(15, 10193778, 0, 0, 0, 9, 0, 69981, 0, 0, 0, '', 'Bree''jo - while the quest is taken'),
(15, 10193778, 0, 0, 0, 48, 0, 429663, 0, 0, 0, '', 'Bree''jo - until credited'),
(15, 10193780, 0, 0, 0, 9, 0, 69981, 0, 0, 0, '', 'Duncan Ironeye - while the quest is taken'),
(15, 10193780, 0, 0, 0, 48, 0, 429664, 0, 0, 0, '', 'Duncan Ironeye - until credited');
