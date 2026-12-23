-- A quest objective met by walking up to a quest giver is credited from that spawn alone: the same creature has other
-- spawns for later quest phases. An optional objective met by talking to a quest giver is credited when the gossip
-- window opens, and the script leaves the quest giver menu to the core. Both rows run only for a player whose quest
-- is taken and incomplete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (-99482443, -99402029);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, -99482443, 0, 0, 47, 0, 86836, 8, 0, '', 'Orweyna - arrival credit only while the quest is incomplete'),
(22, 1, -99402029, 0, 0, 47, 0, 86836, 8, 0, '', 'Orweyna - talk credit only while the quest is incomplete');

UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry` IN (237234, 241070);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (-99482443, -99402029);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(-99482443, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 241070, 7, 'Orweyna - A player on the quest within 20 yd - Arrival credit'),
(-99402029, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 259090, 7, 'Orweyna - On gossip hello - Credit of the talk');
