-- Stellar Vortex chain in the Storm Fields: 92944 Sifting Through Void, 92946 and 92948. The vortex at the quest's map point,
-- the Void Anomalies around the vortexes, and the two places only the vortex leads into:
-- the cave with the three tablets and the chamber of Akintunde the Unstoppable. Positions
-- are the quests' own map points (quest_poi_points), z from the navmesh.

DELETE FROM `creature` WHERE `guid` BETWEEN 99590000 AND 99590099;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99590000, 253093, 2771, 0, 0, 0, 0, -1, 81474, 1805.00, 713.00, -135.91, 0, 120, 0, 0),
(99590001, 256403, 2771, 0, 0, 0, 0, -1, 0, 1805.00, 713.00, -135.91, 0, 120, 0, 0),
(99590002, 257651, 2771, 0, 0, 0, 0, -1, 0, 1699.00, 798.00, -206.93, 0, 120, 0, 0),
(99590003, 259280, 2771, 0, 0, 0, 0, -1, 0, 1670.00, 864.00, -177.83, 0, 120, 0, 0),
(99590004, 259282, 2771, 0, 0, 0, 0, -1, 0, 1728.00, 803.00, -207.14, 0, 120, 0, 0),
(99590005, 259284, 2771, 0, 0, 0, 0, -1, 0, 1699.00, 767.00, -208.88, 0, 120, 0, 0),
(99590006, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1816.41, 719.23, -139.98, 0, 30, 0, 0),
(99590007, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1805.31, 726.00, -137.11, 0, 30, 0, 0),
(99590008, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1793.90, 719.76, -133.26, 0, 30, 0, 0),
(99590009, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1793.59, 706.77, -131.87, 0, 30, 0, 0),
(99590010, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1804.69, 700.00, -134.48, 0, 30, 0, 0),
(99590011, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1816.10, 706.24, -138.73, 0, 30, 0, 0),
(99590012, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1732.41, 781.23, -120.51, 0, 30, 0, 0),
(99590013, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1714.77, 786.41, -117.91, 0, 30, 0, 0),
(99590014, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1709.59, 768.77, -117.02, 0, 30, 0, 0),
(99590015, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1727.23, 763.59, -119.98, 0, 30, 0, 0),
(99590016, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1752.41, 819.23, -114.34, 0, 30, 0, 0),
(99590017, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1734.77, 824.41, -114.71, 0, 30, 0, 0),
(99590018, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1729.59, 806.77, -117.86, 0, 30, 0, 0),
(99590019, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1747.23, 801.59, -119.49, 0, 30, 0, 0),
(99590020, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1711.41, 739.23, -109.52, 0, 30, 0, 0),
(99590021, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1693.77, 744.41, -105.11, 0, 30, 0, 0),
(99590022, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1688.59, 726.77, -96.15, 0, 30, 0, 0),
(99590023, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1706.23, 721.59, -101.88, 0, 30, 0, 0),
(99590024, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1664.41, 843.23, -110.90, 0, 30, 0, 0),
(99590025, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1646.77, 848.41, -103.54, 0, 30, 0, 0),
(99590026, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1641.59, 830.77, -101.35, 0, 30, 0, 0),
(99590027, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1659.23, 825.59, -107.70, 0, 30, 0, 0),
(99590028, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1545.41, 949.23, -68.20, 0, 30, 0, 0),
(99590029, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1527.77, 954.41, -65.48, 0, 30, 0, 0),
(99590030, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1522.59, 936.77, -74.25, 0, 30, 0, 0),
(99590031, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1540.23, 931.59, -76.27, 0, 30, 0, 0),
(99590032, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1464.41, 924.23, -74.53, 0, 30, 0, 0),
(99590033, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1446.77, 929.41, -69.29, 0, 30, 0, 0),
(99590034, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1441.59, 911.77, -70.04, 0, 30, 0, 0),
(99590035, 253154, 2771, 0, 0, 0, 0, -1, 144177, 1459.23, 906.59, -75.45, 0, 30, 0, 0),
(99590036, 257675, 2771, 0, 0, 0, 0, -1, 0, 1875.00, 768.00, -220.30, 0, 120, 0, 0);

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (253093, 253154, 256403, 257651, 257675, 259280, 259282, 259284);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (253093, 253154, 256403, 257651, 257675, 259280, 259282, 259284);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(253093, 0, 0, 0, 10, 2, 5, 0, 0, 1, 33, 253093, 0, 7, 0, 0, 0, 0, 'Stellar Vortex - player within 5 yd - quest credit 253093'),
(253154, 0, 0, 1, 10, 2, 5, 1000, 1000, 1, 33, 253154, 0, 7, 0, 0, 0, 0, 'Void Anomaly - player within 5 yd - quest credit 253154'),
(253154, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 0, 30, 1, 0, 0, 0, 0, 'Void Anomaly - Linked - Despawn, respawn after 30 s'),
(256403, 0, 0, 1, 10, 2, 5, 0, 0, 1, 33, 256403, 0, 7, 0, 0, 0, 0, 'Northernmost Stellar Vortex - player within 5 yd - quest credit 256403'),
(256403, 0, 1, 0, 61, 0, 0, 0, 0, 0, 62, 2771, 0, 7, 1712, 800, -208, 3.1, 'Northernmost Stellar Vortex - Linked - Teleport to the cave with the tablets (92946)'),
(256403, 0, 2, 3, 10, 2, 5, 0, 0, 1, 33, 256403, 0, 7, 0, 0, 0, 0, 'Northernmost Stellar Vortex - player within 5 yd - quest credit 256403'),
(256403, 0, 3, 0, 61, 0, 0, 0, 0, 0, 62, 2771, 0, 7, 1829, 768, -221, 0.2, 'Northernmost Stellar Vortex - Linked - Teleport to the chamber of Akintunde the Unstoppable (92948)'),
(257651, 0, 0, 0, 10, 2, 5, 0, 0, 1, 62, 2771, 0, 7, 1822, 717, -141, 0.1, 'Stellar Vortex in the cave - player within 5 yd - Teleport to the surface'),
(257675, 0, 0, 0, 10, 2, 5, 0, 0, 1, 62, 2771, 0, 7, 1822, 717, -141, 0.1, 'Stellar Vortex in the chamber - player within 5 yd - Teleport to the surface'),
(259280, 0, 0, 0, 10, 2, 5, 0, 0, 1, 33, 259280, 0, 7, 0, 0, 0, 0, 'Tablet of Empire - player within 5 yd - quest credit 259280'),
(259282, 0, 0, 0, 10, 2, 5, 0, 0, 1, 33, 259282, 0, 7, 0, 0, 0, 0, 'Tablet of Conquest - player within 5 yd - quest credit 259282'),
(259284, 0, 0, 0, 10, 2, 5, 0, 0, 1, 33, 259284, 0, 7, 0, 0, 0, 0, 'Tablet of Annihilation - player within 5 yd - quest credit 259284');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=0 AND `SourceEntry` IN (253093, 253154, 256403, 257651, 257675, 259280, 259282, 259284);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 253093, 0, 0, 47, 0, 92944, 8, 0, 0, '253093 - only while quest 92944 is incomplete'),
(22, 1, 253154, 0, 0, 47, 0, 92944, 8, 0, 0, '253154 - only while quest 92944 is incomplete'),
(22, 1, 256403, 0, 0, 47, 0, 92946, 8, 0, 0, '256403 - only while quest 92946 is incomplete'),
(22, 3, 256403, 0, 0, 47, 0, 92948, 8, 0, 0, '256403 - only while quest 92948 is incomplete'),
(22, 1, 259280, 0, 0, 47, 0, 92946, 8, 0, 0, '259280 - only while quest 92946 is incomplete'),
(22, 1, 259282, 0, 0, 47, 0, 92946, 8, 0, 0, '259282 - only while quest 92946 is incomplete'),
(22, 1, 259284, 0, 0, 47, 0, 92946, 8, 0, 0, '259284 - only while quest 92946 is incomplete');
