-- A quest objective met by walking up to a quest giver is credited from that spawn alone: the same creature has other
-- spawns for later quest phases. An optional objective met by talking to a quest giver is credited when the gossip
-- window opens, and the script leaves the quest giver menu to the core. The two credits run only for a player whose
-- quest is taken and incomplete. The first Orweyna also speaks when a quest is accepted from her and when both quests of the
-- Alndust are brought back. Beside the second one, at the edge of the Den, Ku'paal pleads with her when a player comes to talk to him.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `SourceEntry` IN (-99482443, -99402029);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, -99482443, 0, 0, 47, 0, 86836, 8, 0, '', 'Orweyna - arrival credit only while the quest is incomplete'),
(22, 3, -99482443, 0, 0, 47, 0, 86851, 2, 0, '', 'Orweyna - conversation only with quest 86851 complete'),
(22, 3, -99482443, 0, 0, 47, 0, 86855, 2, 0, '', 'Orweyna - conversation only with quest 86855 complete'),
(22, 1, -99402029, 0, 0, 47, 0, 86836, 8, 0, '', 'Orweyna - talk credit only while the quest is incomplete'),
(22, 2, -99402029, 0, 0, 48, 0, 459374, 0, 1, '', 'Orweyna - Ku''paal speaks after the talk with Yinaa'),
(22, 2, -99402029, 0, 0, 48, 0, 459375, 0, 1, '', 'Orweyna - Ku''paal speaks after the talk with Naynar'),
(22, 2, -99402029, 0, 0, 48, 0, 459376, 0, 1, '', 'Orweyna - Ku''paal speaks after the talk with Doecha'),
(22, 2, -99402029, 0, 0, 48, 0, 459812, 0, 0, '', 'Orweyna - Ku''paal speaks while the talk with him is open');

UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry` IN (237234, 241070);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (-99482443, -99402029);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(-99482443, 0, 0, 0, 10, 1, 20, 1000, 1000, 1, 33, 241070, 7, 'Orweyna - A player on the quest within 20 yd - Arrival credit'),
(-99482443, 0, 1, 0, 19, 86857, 0, 0, 0, 0, 143, 979935, 7, 'Orweyna - On quest 86857 accepted - conversation'),
(-99482443, 0, 2, 0, 10, 1, 20, 60000, 60000, 1, 143, 982096, 7, 'Orweyna - A player with both quests complete within 20 yd - conversation'),
(-99402029, 0, 0, 0, 64, 0, 0, 0, 0, 0, 33, 259090, 7, 'Orweyna - On gossip hello - Credit of the talk'),
(-99402029, 0, 1, 0, 10, 1, 25, 60000, 60000, 1, 143, 985571, 7, 'Orweyna - A player with only the talk with Ku''paal open within 25 yd - conversation');
