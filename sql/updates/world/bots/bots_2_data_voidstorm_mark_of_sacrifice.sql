-- The Mark of Sacrifice (92508): a player who reaches Nexus-Point Antius meets Leona Darkstrider. The credit creature
-- (255718) stands beside Leona and at the Zygor row of the hunt, so a player who comes from another side is credited too.
-- Each of the void creatures the guide names gives its Void "Ink" (256954) when it dies; the Duskcry Voidwalker's and the
-- Whipwind Shredclaw's rows are in bots_2_data_voidstorm_creatures.sql.
-- Points: quest_poi_points (Leona), Zygor (the hunt). Ground z: the navmesh floor. Estimates: the second point, both ranges, and the ink at the
-- kill in place of Leona's collection button.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=255718 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 255718, 0, 0, 47, 0, 92508, 8, 0, 0, '', '255718 credits by approach - quest 92508 in progress'),
(22, 1, 255718, 0, 0, 48, 0, 467012, 0, 0, 0, '', '255718 credits by approach - quest 92508 in progress');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988108 AND 99988109;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988108, 255718, 2771, 2074.4, 1632.3, -36.6, 0, 30, 0, 0),
(99988109, 255718, 2771, 2134.1, 1827.6, -51.5, 0.0, 30, 0, 0);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=255718;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=255718;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=235561;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=235563;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (235561, 235563, 255718);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(255718, 0, 0, 0, 10, 2, 40, 0, 0, 1, 33, 255718, 0, 7, 0, 0, 0, 0, 'Player within 40 yd - Credit'),
(235561, 0, 0, 0, 6, 0, 0, 0, 0, 0, 33, 256954, 0, 7, 0, 0, 0, 0, 'Clawing Voidwalker - On death - Credit Void Ink (quest 92508)'),
(235563, 0, 0, 0, 6, 0, 0, 0, 0, 0, 33, 256954, 0, 7, 0, 0, 0, 0, 'Hovering Siphoid - On death - Credit Void Ink (quest 92508)');
