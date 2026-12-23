-- Sendrax's signal flare option, the dragons' arrival credit, and Majordomo Selistra's orders option.

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91100 AND `OptionID` = 1;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91100, 55637, 1, 0, 'Send the signal flare to alert the dragons of our arrival.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 193372;

/* The arrival is credited on sight and without a cooldown, so that every player gets it on their own progress
   and one player's credit does not hold back the next one's. */
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND ((`entryorguid` = 193362 AND `id` IN (2, 3)) OR (`entryorguid` = 193363 AND `id` = 2) OR `entryorguid` = 193372);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(193362, 0, 2, 3, '', 62, 0, 100, 0, 91100, 1, 0, 0, 0, '', 33, 193989, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sendrax - On gossip option 1 selected - signal flare credit to the invoker'),
(193362, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sendrax - Linked - close gossip'),
(193363, 0, 2, 0, '', 10, 0, 100, 0, 1, 20, 0, 0, 1, '', 33, 193990, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sendrax - Player in line of sight out of combat - dragons arrival credit to the invoker'),
(193372, 0, 0, 1, '', 62, 0, 100, 0, 28739, 2, 0, 0, 0, '', 33, 194042, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Majordomo Selistra - On gossip option 2 selected - orders credit to the invoker'),
(193372, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Majordomo Selistra - Linked - close gossip');

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 15 AND ((`SourceGroup` = 91100 AND `SourceEntry` = 1) OR (`SourceGroup` = 28739 AND `SourceEntry` = 2)))
 OR (`SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 3 AND `SourceEntry` = 193363 AND `SourceId` = 0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91100, 1, 0, 0, 48, 0, 429414, 0, 0, 0, 0, 0, '', 'Sendrax gossip: signal flare not sent'),
(15, 28739, 2, 0, 0, 48, 0, 429418, 0, 0, 0, 0, 0, '', 'Majordomo Selistra gossip: orders not received'),
(22, 3, 193363, 0, 0, 48, 0, 429414, 0, 1, 0, 0, 0, '', 'Sendrax arrival credit: signal flare sent'),
(22, 3, 193363, 0, 0, 48, 0, 429415, 0, 0, 0, 0, 0, '', 'Sendrax arrival credit: arrival not credited');
