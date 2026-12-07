-- Wildsprings Shrub (377002), quest 65907 "Favorite Fruit": a chest whose loot table (377002) gives the
-- quest-required Wild Bushfruit (192743), nine spawns in Ohn'ahran Plains, 30 s respawn (one shrub lies within the guide row's 25 yd). Feed Wild Bushfruit (spell 377869)
-- hitting a Mudstomper credits Kill Credit (190396).
-- chestRestockTime (Data2) 30 s, the reference world DB's value: at 1 s one shrub restocks before the looter has walked away.
UPDATE `gameobject_template` SET `Data1` = 377002, `Data2` = 30 WHERE `entry` = 377002;

DELETE FROM `gameobject_loot_template` WHERE `Entry` = 377002;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(377002, 0, 192743, 100, 1, 1, 0, 1, 1, 'Wildsprings Shrub - Wild Bushfruit');

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99471514 AND 99471522;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99471514, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2152.11, 2702.74, 542.647, 4.96382, 0, 0, 0.612866, -0.790187, 30, 255, 1, '', NULL, 0),
(99471515, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2135.13, 2690.8, 543.165, 5.96914, 0, 0, 0.156378, -0.987697, 30, 255, 1, '', NULL, 0),
(99471516, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2123.28, 2737.16, 527.921, 2.84875, 0, 0, 0.989300, 0.145899, 30, 255, 1, '', NULL, 0),
(99471517, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2152.56, 2741.07, 535.266, 2.18901, 0, 0, 0.888701, 0.458486, 30, 255, 1, '', NULL, 0),
(99471518, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2169.49, 2772.38, 534.431, 1.92591, 0, 0, 0.820883, 0.571097, 30, 255, 1, '', NULL, 0),
(99471519, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2208.8, 2786.51, 529.766, 2.87624, 0, 0, 0.991211, 0.132287, 30, 255, 1, '', NULL, 0),
(99471520, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2199.39, 2837.05, 528.149, 1.20727, 0, 0, 0.567639, 0.823278, 30, 255, 1, '', NULL, 0),
(99471521, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2176.52, 2858.8, 527.244, 0.952011, 0, 0, 0.458232, 0.888832, 30, 255, 1, '', NULL, 0),
(99471522, 377002, 2444, 0, 0, '0', 0, 0, 0, -1, -2172.18, 2796.38, 533.058, 4.535, 0, 0, 0.766962, -0.641693, 30, 255, 1, '', NULL, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (192594, 192596) AND `id` = 102;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(192594, 0, 102, 0, 8, 0, 100, 0, 377869, 0, 0, 0, 0, 33, 190396, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lounging Mudstomper - On Spell Hit Feed Wild Bushfruit - Invoker Kill Credit Kill Credit'),
(192596, 0, 102, 0, 8, 0, 100, 0, 377869, 0, 0, 0, 0, 33, 190396, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Mudstomper Calf - On Spell Hit Feed Wild Bushfruit - Invoker Kill Credit Kill Credit');
