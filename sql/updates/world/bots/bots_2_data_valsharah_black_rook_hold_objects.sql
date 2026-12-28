-- Black Rook Hold quests.
-- 38718: Kur'talos Ravencrest's Sigil (243089), whose spell gives the credit. 38714: Stareye's Orders (241638) in the guard
-- tower, whose spell gives the credit, and the Warden's Glaive (241639) at the Midnight Forge, whose script gives it. Their
-- places are the quest points of the quest guides on the floor there.
-- 38719: Cassiel Nightthorn (94976) holds menu 18575; his script rows are in bots_2_data_six_maps_smart_scripts.sql.

DELETE FROM `gameobject` WHERE `guid` IN (99572040, 99572041, 99572042);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99572040, 243089, 1220, '0', 3018, 7353, 64.7, 0, 0.0, 1.0, 30, 255, 1),
(99572041, 241638, 1220, '0', 2894, 7355, 78.1, 0, 0.0, 1.0, 30, 255, 1),
(99572042, 241639, 1220, '0', 3074.5, 7290, 51.6, 0, 0.0, 1.0, 30, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=241639;

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (241639);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(241639, 1, 0, 0, 64, 0, 0, 0, 0, 0, 33, 94911, 0, 7, 0, 0, 'Warden\'s Glaive - On use - Quest credit: Midnight Forge checked');

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (94976);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(94976, 18575);

UPDATE `gossip_menu_option` SET `GossipOptionID`=44304 WHERE `MenuID`=18575 AND `OptionID`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (18575);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, 18575, 0, 0, 0, 47, 0, 38719, 8, 0, 'Cassiel Nightthorn shows option 0 while quest 38719 is incomplete');
