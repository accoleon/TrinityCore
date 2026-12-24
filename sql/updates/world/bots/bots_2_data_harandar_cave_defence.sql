-- The defence of the vision walker in the cave behind the falls: her option starts it, and the death of the attacker
-- credits it.
-- The option shows while the quest is in the log and incomplete. Picking it gives the talk credit and summons the
-- attacker at the cave's mouth for that player alone (a personal spawn), so players defend at the same time without
-- sharing one. An attacker that evades despawns, and one left without a fight despawns after a minute; the option starts
-- the defence again. The guide names waves of enemies; no source names their creatures, so the attacker comes alone.
-- The turn-in stands on the ledge under the mouth, in the middle of the falls, at all times.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10245986 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 10245986, 0, 0, 0, 47, 0, 91136, 8, 0, '', 'Su\'meera - show the ready option while Memories in Stone is incomplete');

DELETE FROM `creature` WHERE `guid`=99917101;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99917101, 245728, 2694, 1187.67, -640.155, 1211.82, 3.26371, 300);

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry`=245744;
UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=245986;

-- 3087 is the level scaling of the zone's creatures.
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3087 WHERE `Entry`=245744 AND `DifficultyID`=0;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=245986;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(245986, 10245986);

DELETE FROM `gossip_menu` WHERE `MenuID`=10245986;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10245986, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=10245986;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`) VALUES
(10245986, 134219, 0, 'I\'m ready.', 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (245744, 245986);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(245744, 0, 0, 0, 7, 0, 41, 0, 0, 0, 0, 1, 0, 0, 0, 0, 'Neekat - On evade - Despawn'),
(245986, 0, 0, 1, 62, 10245986, 72, 0, 0, 0, 0, 7, 0, 0, 0, 0, 'Su\'meera - On ready option selected - Close gossip'),
(245986, 0, 1, 2, 61, 0, 33, 245986, 0, 0, 0, 7, 0, 0, 0, 0, 'Su\'meera - On link - Talk credit to the invoker'),
(245986, 0, 2, 0, 61, 0, 12, 245744, 4, 60000, 7, 8, 1223.72, -651.847, 1238.26, 5.83152, 'Su\'meera - On link - Summon Neekat for the invoker alone, attacking him');
