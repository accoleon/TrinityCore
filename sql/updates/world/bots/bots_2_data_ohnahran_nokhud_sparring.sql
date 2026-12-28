-- Unwelcome Outsider (66021), the Nokhud centaurs of Maruukai: Fighter 187297, Brute 187299, Spearthrower 191570.
-- The gossip option 55277 "Let's spar." turns the centaur hostile and it attacks the player; at 15% health it surrenders:
-- every player on its tap list gets kill credit 187297, it restores its faction, evades, leaves after 3 s and is back at full
-- health 30 s later. It cannot drop below 10% health while sparring, so a hard hit does not kill it.
-- The option shows while the quest is in the log and incomplete. The menu id and the health limits are estimates.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=55277 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 55277, 0, 0, 0, 47, 0, 66021, 8, 0, '', 'Nokhud centaurs - show gossip option 55277 while quest 66021 is incomplete');

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry` IN (187297, 187299, 191570);
UPDATE `creature_template` SET `KillCredit1`=195329, `KillCredit2`=0 WHERE `entry`=187297;
UPDATE `creature_template` SET `KillCredit1`=187297, `KillCredit2`=195329 WHERE `entry`=187299;
UPDATE `creature_template` SET `KillCredit1`=187297, `KillCredit2`=0 WHERE `entry`=191570;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (187297, 187299, 191570);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(187297, 55277),
(187299, 55277),
(191570, 55277);

DELETE FROM `gossip_menu` WHERE `MenuID`=55277;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(55277, 1);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=55277;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(55277, 55277, 0, 'Let\'s spar.');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (187297, 187299, 191570) ;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(187297, 0, 0, 20, 62, 55277, 0, 0, 0, 72, 0, 0, 7, 'Nokhud Fighter - On gossip option 0 of menu 55277 selected - Close gossip'),
(187297, 0, 20, 21, 61, 0, 0, 0, 0, 2, 14, 0, 1, 'Nokhud Fighter - Linked - Set faction 14'),
(187297, 0, 21, 22, 61, 0, 0, 0, 0, 42, 0, 10, 1, 'Nokhud Fighter - Linked - Set invincibility at 10% health'),
(187297, 0, 22, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 'Nokhud Fighter - Linked - Attack the gossip player'),
(187297, 0, 23, 24, 2, 0, 15, 1000, 1000, 33, 187297, 0, 1, 'Nokhud Fighter - At 15% health - Give kill credit Nokhud Fighter (187297) to the tap list'),
(187297, 0, 24, 25, 61, 0, 0, 0, 0, 2, 0, 0, 1, 'Nokhud Fighter - Linked - Restore faction'),
(187297, 0, 25, 27, 61, 0, 0, 0, 0, 24, 0, 0, 1, 'Nokhud Fighter - Linked - Evade'),
(187297, 0, 26, 0, 7, 0, 0, 0, 0, 2, 0, 0, 1, 'Nokhud Fighter - On evade - Restore faction'),
(187297, 0, 27, 28, 61, 0, 0, 0, 0, 83, 1, 0, 1, 'Nokhud Fighter - Linked - Remove the gossip flag'),
(187297, 0, 28, 0, 61, 0, 0, 0, 0, 41, 3000, 30, 1, 'Nokhud Fighter - Linked - Despawn in 3 s, respawn 30 s later'),
(187299, 0, 0, 20, 62, 55277, 0, 0, 0, 72, 0, 0, 7, 'Nokhud Brute - On gossip option 0 of menu 55277 selected - Close gossip'),
(187299, 0, 20, 21, 61, 0, 0, 0, 0, 2, 14, 0, 1, 'Nokhud Brute - Linked - Set faction 14'),
(187299, 0, 21, 22, 61, 0, 0, 0, 0, 42, 0, 10, 1, 'Nokhud Brute - Linked - Set invincibility at 10% health'),
(187299, 0, 22, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 'Nokhud Brute - Linked - Attack the gossip player'),
(187299, 0, 23, 24, 2, 0, 15, 1000, 1000, 33, 187297, 0, 1, 'Nokhud Brute - At 15% health - Give kill credit Nokhud Fighter (187297) to the tap list'),
(187299, 0, 24, 25, 61, 0, 0, 0, 0, 2, 0, 0, 1, 'Nokhud Brute - Linked - Restore faction'),
(187299, 0, 25, 27, 61, 0, 0, 0, 0, 24, 0, 0, 1, 'Nokhud Brute - Linked - Evade'),
(187299, 0, 26, 0, 7, 0, 0, 0, 0, 2, 0, 0, 1, 'Nokhud Brute - On evade - Restore faction'),
(187299, 0, 27, 28, 61, 0, 0, 0, 0, 83, 1, 0, 1, 'Nokhud Brute - Linked - Remove the gossip flag'),
(187299, 0, 28, 0, 61, 0, 0, 0, 0, 41, 3000, 30, 1, 'Nokhud Brute - Linked - Despawn in 3 s, respawn 30 s later'),
(191570, 0, 0, 20, 62, 55277, 0, 0, 0, 72, 0, 0, 7, 'Nokhud Spearthrower - On gossip option 0 of menu 55277 selected - Close gossip'),
(191570, 0, 20, 21, 61, 0, 0, 0, 0, 2, 14, 0, 1, 'Nokhud Spearthrower - Linked - Set faction 14'),
(191570, 0, 21, 22, 61, 0, 0, 0, 0, 42, 0, 10, 1, 'Nokhud Spearthrower - Linked - Set invincibility at 10% health'),
(191570, 0, 22, 0, 61, 0, 0, 0, 0, 49, 0, 0, 7, 'Nokhud Spearthrower - Linked - Attack the gossip player'),
(191570, 0, 23, 24, 2, 0, 15, 1000, 1000, 33, 187297, 0, 1, 'Nokhud Spearthrower - At 15% health - Give kill credit Nokhud Fighter (187297) to the tap list'),
(191570, 0, 24, 25, 61, 0, 0, 0, 0, 2, 0, 0, 1, 'Nokhud Spearthrower - Linked - Restore faction'),
(191570, 0, 25, 27, 61, 0, 0, 0, 0, 24, 0, 0, 1, 'Nokhud Spearthrower - Linked - Evade'),
(191570, 0, 26, 0, 7, 0, 0, 0, 0, 2, 0, 0, 1, 'Nokhud Spearthrower - On evade - Restore faction'),
(191570, 0, 27, 28, 61, 0, 0, 0, 0, 83, 1, 0, 1, 'Nokhud Spearthrower - Linked - Remove the gossip flag'),
(191570, 0, 28, 0, 61, 0, 0, 0, 0, 41, 3000, 30, 1, 'Nokhud Spearthrower - Linked - Despawn in 3 s, respawn 30 s later'),
(187297, 0, 29, 0, 0, 5000, 20000, 27000, 30000, 11, 372474, 0, 2, 'Nokhud Fighter - In combat - Cast 372474'),
(191570, 0, 29, 0, 0, 5000, 20000, 27000, 30000, 11, 372839, 0, 2, 'Nokhud Spearthrower - In combat - Cast 372839');
