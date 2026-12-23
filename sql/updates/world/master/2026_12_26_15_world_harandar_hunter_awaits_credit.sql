-- A quest objective met by walking up to a quest giver is credited from that spawn alone: the same creature has other
-- spawns for later quest phases. An optional objective met by talking to a quest giver is credited when the gossip
-- window opens, and the script leaves the quest giver menu to the core. Both rows run only for a player whose quest
-- is taken and incomplete.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (241070, 237234);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (-99482443, -99402029);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(-99482443, 0, 0, 0, '', 10, 0, 100, 0, 1, 20, 1000, 1000, 1, '', 33, 241070, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - A player on the quest within 20 yd - Arrival credit'),
(-99402029, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 259090, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Orweyna - On gossip hello - Credit of the talk');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceId` = 0 AND `SourceEntry` IN (-99482443, -99402029);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(22, 1, -99482443, 0, 0, 47, 0, 86836, 8, 0, '', 0, 0, 0, '', 'Orweyna - arrival credit only while the quest is incomplete'),
(22, 1, -99402029, 0, 0, 47, 0, 86836, 8, 0, '', 0, 0, 0, '', 'Orweyna - talk credit only while the quest is incomplete');
