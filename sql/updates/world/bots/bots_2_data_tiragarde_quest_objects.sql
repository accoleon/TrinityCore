-- Tiragarde Sound: The Adventurer's Society (48793) and the posters of WANTED: Raging Earthguard (51367) and WANTED:
-- Quartermaster Ssylis (51384).
-- 48793: the backpack credits once it is searched (its key spell 265612).
-- Roughneck Riders (49417): the Tether Shot takes Greatfeather only; his credit is in his own script. The ride on him is not scripted.
-- Places: quest_poi_points and the guides' points, heights from the map. Estimates: the facings.
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=282438;

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99945171 AND 99945173;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945171, 289310, 1643, 909, 1048.3, 62.94, 1.2, 0.564642, 0.825336, 120, 255, 1),
(99945172, 289361, 1643, 963.3, 1849.8, 1.85, 0, 0.000000, 1.000000, 120, 255, 1),
(99945173, 282438, 1643, 278.5, 2242.1, 90.95, 2, 0.841471, 0.540302, 120, 255, 1);

DELETE FROM `gameobject_queststarter` WHERE (`id`=289310 AND `quest`=51367) OR (`id`=289361 AND `quest`=51384);
INSERT INTO `gameobject_queststarter` (`id`, `quest`) VALUES
(289310, 51367),
(289361, 51384);

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=282438;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(282438, 1, 0, 0, 64, 1, 0, 0, 0, 33, 128392, 0, 7, 0, 'Backpack - Searched - Quest credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=256465;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(17, 0, 256465, 0, 0, 51, 1, 5, 137128, 0, 0, 'Tether Shot - target Greatfeather');

-- Aiding the Wharf (48540): Hera Copeland hands over the Satchel of Seaweed when spoken to; her answer is in
-- bots_2_data_six_maps_smart_scripts.sql.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=126675 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 126675, 0, 0, 47, 0, 48540, 8, 0, 0, 'Hera Copeland - while the quest needs it');

-- That's Not My Fetish (47949): the Pig Effigy offers it while Trevor Hightide's captors (47946) are still being fought. Estimate: the guide's order.
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=47949;

-- Cured Ham (47950): the Pig Fetish, tossed at the campfire, credits the burning.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=128526;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=128526;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(128526, 0, 0, 0, 8, 255030, 33, 128526, 7, 'Fire Bunny - Hit by the Pig Fetish - Quest credit');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=255030 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(13, 1, 255030, 0, 0, 31, 0, 3, 128526, 0, 0, 'Pig Fetish - hits the campfire');

-- Pulse of the Wharf (48353): a talk with each of the three credits it; their answers are in bots_2_data_six_maps_smart_scripts.sql.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (125945, 125947, 125950) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 125945, 0, 0, 47, 0, 48353, 8, 0, 0, 'Aaron Gutier - while the quest needs it'),
(22, 1, 125947, 0, 0, 47, 0, 48353, 8, 0, 0, 'Ginger Freelin - while the quest needs it'),
(22, 1, 125950, 0, 0, 47, 0, 48353, 8, 0, 0, 'Julian Nichols - while the quest needs it');
