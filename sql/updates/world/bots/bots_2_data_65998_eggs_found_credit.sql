-- Future of the Flights (65998): "Infused dragon eggs found" (objective 427477, Kill Credit: Find Eggs [DNT] 191884) is
-- given by coming close to the Ruby Dragon Eggs, which break open into Infused Ruby Whelplings (186822). The
-- whelpling objective (427478) is SEQUENCED after it, so no whelpling kill counts until 191884 is credited, and
-- nothing on this server gave that credit. The eggs (191904) and the whelplings standing at the egg clutches credit
-- 191884 to a player holding the quest who comes within line of sight of them.
-- Only a player with 65998 in the log takes the credit.
-- Ruby Dragon Eggs stand at every egg clutch of the quest, not only at the first one (4051,160): the guide's
-- "Run next to the Ruby Dragon Eggs |q 65998/1 |goto 55.18,22.72" point is the third clutch (4164,252), and the
-- whelplings there are the quest's kill targets, so once they are killed nothing at that point gives the credit.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry` IN (186822, 191904);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 186822, 0, 0, 9, 0, 65998, 0, 0, '', 'Infused Ruby Whelpling - LOS credit only while quest 65998 is taken'),
(22, 1, 191904, 0, 0, 9, 0, 65998, 0, 0, '', 'Ruby Dragon Eggs - LOS credit only while quest 65998 is taken');

-- The fourth clutch stands at RestedXP's point for the eggs (54.15, 21.99), inside the quest's own map area. Estimate: its three whelplings,
-- the number at the other clutches.

DELETE FROM `creature` WHERE `guid` IN (99465998, 99465999, 99466000, 99466001, 99466002, 99466003);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99465998, 191904, 2444, 13644, 4116.4, 108.6, 42.7, 1.94136),
(99465999, 191904, 2444, 13644, 4164.2, 252.5, 41.2, 1.94136),
(99466000, 191904, 2444, 13644, 4202.87, 334.4, 39.2, 1.94136),
(99466001, 186822, 2444, 13644, 4204.6, 335.6, 39.3, 1.94136),
(99466002, 186822, 2444, 13644, 4201.2, 335.4, 39.3, 1.94136),
(99466003, 186822, 2444, 13644, 4203.2, 332.4, 39.3, 1.94136);

UPDATE `creature_template` SET `faction`=14, `AIName`='SmartAI' WHERE `entry`=186822;
UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=191904;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (186822, 191904);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(186822, 0, 0, 0, 10, 0, 30, 1000, 1000, 1, 33, 191884, 7, 'Infused Ruby Whelpling - OOC LOS hostile player 30 yd - Kill Credit: Find Eggs 191884 (quest 65998)'),
(191904, 0, 0, 0, 10, 2, 15, 1000, 1000, 1, 33, 191884, 7, 'Ruby Dragon Eggs - OOC LOS player 15 yd - Kill Credit: Find Eggs 191884 (quest 65998)');
