-- Kun-Lai Summit's quest objects and people: Comin' Round the Mountain (30487), No Pack Left Behind (30600), Grummle! Grummle! Grummle! (30610),
-- Oil Stop (30614), Resupplying One Keg (30618), A Line Unbroken (30715), Gourmet Kafa (30743), Lessons from History (30801), By the Falls, For
-- the Fallen (30807), A Funeral (30820) and Unbound (29587).
-- One Traveler's Misfortune (30683): a search of the Abandoned Wreckage credits it; General Sho Lien stands beside it.
-- Brother Rabbitsfoot (59452) and Brother Yakshoe (59894) wait at the Dooker Dome: 30610, 30611 and The Leader Hozen (30612).
-- 30487: Ji-Lu's Cart takes its rider to the pass at once; coming to the caravan there credits the mountain pass. The ride is not scripted.
-- 30600: each of the Dead Packers, searched, hands over one Grummlepack and is gone for a while.
-- 30610: a pack of Grummle Gear credits when clicked; the grummle that comes for it is not scripted.
-- 30612: a click on Chomp Chomp enrages him, and the Ook of Dook stands on the floor beside him; the fight between the two is not scripted.
-- 29587, 30715: the captured farmers and the three spirits answer a click.
-- The loot of the Stolen Supplies and of the Waterfall-Polished Stones, and the spells of the kafa deposits and of the tablet and of the wreckage, are upstream's.
-- Places: quest_poi_points and the guides' points, some yards from the creatures that stand there, heights from the map. Estimates: the single
-- places, the number and the respawn of the objects, the facings.
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry` IN (54990, 59408, 59419, 59896, 59897, 59898, 61806, 61808, 61810);
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=59419;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (59408, 59419, 59896, 59898, 60022);
UPDATE `creature_template` SET `flags_extra`=128 WHERE `entry`=60022;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (211530, 211545, 211686);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99945210 AND 99945325;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945210, 211266, 870, 3492.8, 1143.5, 733.93, 1.41, 0.648034, 0.761612, 30, 255, 1),
(99945211, 211268, 870, 3414.5, 1139.3, 660.58, 1.16, 0.548024, 0.836463, 30, 255, 1),
(99945212, 211269, 870, 3412.6, 1121.8, 661.16, 1.77, 0.773915, 0.633290, 30, 255, 1),
(99945213, 211270, 870, 3611.8, 1258.5, 749.34, 1.08, 0.514136, 0.857709, 30, 255, 1),
(99945214, 211266, 870, 3604.4, 1243.6, 748.55, 4.76, 0.690075, -0.723738, 30, 255, 1),
(99945215, 211268, 870, 3593.0, 1280.3, 748.5, 1.96, 0.830497, 0.557023, 30, 255, 1),
(99945216, 211269, 870, 3644.6, 1243.9, 748.62, 3.44, 0.988890, -0.148651, 30, 255, 1),
(99945217, 211270, 870, 3587.8, 1217.0, 748.55, 5.13, 0.545171, -0.838325, 30, 255, 1),
(99945218, 211266, 870, 3577.9, 1098.8, 760.79, 3.01, 0.997836, 0.065749, 30, 255, 1),
(99945219, 211268, 870, 3576.0, 1265.6, 748.47, 1.64, 0.731146, 0.682221, 30, 255, 1),
(99945220, 211269, 870, 3547.6, 1278.8, 748.67, 5.57, 0.349083, -0.937092, 30, 255, 1),
(99945221, 211270, 870, 3628.3, 1279.8, 748.55, 5.74, 0.268266, -0.963345, 30, 255, 1),
(99945222, 211266, 870, 3614.1, 1266.5, 749.35, 2.15, 0.879590, 0.475732, 30, 255, 1),
(99945223, 211268, 870, 3596.4, 1218.1, 748.55, 3.44, 0.988890, -0.148651, 30, 255, 1),
(99945224, 211269, 870, 3431.9, 1139.1, 657.92, 6.01, 0.136168, -0.990686, 30, 255, 1),
(99945225, 211270, 870, 3621.4, 1239.9, 748.55, 3.03, 0.998444, 0.055767, 30, 255, 1),
(99945226, 211266, 870, 3581.8, 1223.8, 748.55, 1.39, 0.640385, 0.768054, 30, 255, 1),
(99945227, 211268, 870, 3647.9, 1259.0, 748.59, 0.31, 0.154380, 0.988012, 30, 255, 1),
(99945228, 211269, 870, 3458.9, 1223.5, 808.38, 5.95, 0.165823, -0.986156, 30, 255, 1),
(99945229, 211270, 870, 3571.1, 1272.7, 748.31, 5.03, 0.586388, -0.810030, 30, 255, 1),
(99945230, 211266, 870, 3566.4, 1264.8, 748.5, 2.42, 0.935616, 0.353019, 30, 255, 1),
(99945231, 211268, 870, 3621.9, 1268.4, 749.35, 3.31, 0.996457, -0.084104, 30, 255, 1),
(99945232, 211269, 870, 3597.9, 1228.1, 748.55, 3.24, 0.998790, -0.049184, 30, 255, 1),
(99945233, 211270, 870, 3428.6, 1146.8, 656.4, 1.72, 0.757843, 0.652437, 30, 255, 1),
(99945235, 211686, 870, 2974.8, 1965.3, 643.09, 4.13, 0.880347, -0.474331, 20, 255, 1),
(99945237, 211686, 870, 2862.9, 1943.3, 639.32, 0.07, 0.034993, 0.999388, 20, 255, 1),
(99945238, 211686, 870, 2893.1, 1934.7, 635.07, 2.97, 0.996322, 0.085691, 20, 255, 1),
(99945239, 211686, 870, 2863.7, 2007.0, 641.55, 2.33, 0.918788, 0.394751, 20, 255, 1),
(99945240, 211686, 870, 2893.0, 1994.0, 640.06, 5.0, 0.598472, -0.801144, 20, 255, 1),
(99945241, 211686, 870, 2867.6, 1963.7, 637.44, 4.48, 0.784316, -0.620362, 20, 255, 1),
(99945243, 211686, 870, 2867.0, 1900.3, 635.5, 0.99, 0.475032, 0.879969, 20, 255, 1),
(99945244, 211686, 870, 2911.6, 1989.0, 640.44, 0.99, 0.475032, 0.879969, 20, 255, 1),
(99945290, 211454, 870, 2637.7, 2424.3, 704.77, 0.0, 0.000000, 1.000000, 30, 255, 1),
(99945291, 211454, 870, 2805.8, 2499.3, 681.70, 1.37, 0.632673, 0.774419, 30, 255, 1),
(99945292, 211454, 870, 2611.8, 2479.4, 839.62, 2.74, 0.979908, 0.199450, 30, 255, 1),
(99945293, 211454, 870, 2273.0, 2423.2, 602.42, 4.11, 0.885046, -0.465504, 30, 255, 1),
(99945294, 211454, 870, 2290.2, 2332.6, 597.78, 5.48, 0.390885, -0.920440, 30, 255, 1),
(99945295, 211454, 870, 2211.1, 2476.5, 601.44, 0.57, 0.281157, 0.959662, 30, 255, 1),
(99945296, 211454, 870, 2280.9, 2528.6, 680.20, 1.94, 0.824886, 0.565300, 30, 255, 1),
(99945297, 211454, 870, 2212.1, 2477.6, 601.93, 3.31, 0.996457, -0.084104, 30, 255, 1),
(99945298, 211454, 870, 2377.4, 2294.8, 622.75, 4.68, 0.718465, -0.695563, 30, 255, 1),
(99945299, 211454, 870, 2408.8, 2388.2, 673.71, 6.05, 0.116329, -0.993211, 30, 255, 1),
(99945300, 211454, 870, 2409.2, 2351.2, 659.79, 1.14, 0.539632, 0.841901, 30, 255, 1),
(99945301, 211454, 870, 2399.3, 2281.8, 625.48, 2.51, 0.950549, 0.310574, 30, 255, 1),
(99945302, 211454, 870, 2353.7, 2421.1, 687.42, 3.88, 0.932615, -0.360873, 30, 255, 1),
(99945303, 211454, 870, 2343.3, 2449.0, 678.45, 5.25, 0.493920, -0.869507, 30, 255, 1),
(99945304, 211454, 870, 2284.8, 2462.3, 619.03, 0.34, 0.169182, 0.985585, 30, 255, 1),
(99945305, 211454, 870, 2425.8, 2429.0, 722.26, 1.71, 0.754571, 0.656219, 30, 255, 1),
(99945306, 211454, 870, 2513.9, 2496.2, 773.32, 3.08, 0.999526, 0.030791, 30, 255, 1),
(99945307, 211454, 870, 2508.1, 2481.5, 766.99, 4.45, 0.793533, -0.608528, 30, 255, 1),
(99945308, 211454, 870, 2394.6, 2536.3, 728.94, 5.82, 0.229528, -0.973302, 30, 255, 1),
(99945309, 211454, 870, 2667.4, 2454.5, 741.94, 0.91, 0.439462, 0.898261, 30, 255, 1),
(99945310, 211454, 870, 2742.6, 2488.9, 699.95, 2.28, 0.908633, 0.417595, 30, 255, 1),
(99945311, 211454, 870, 2746.6, 2492.4, 700.07, 3.65, 0.967864, -0.251475, 30, 255, 1),
(99945312, 211454, 870, 2553.3, 2305.2, 697.41, 5.02, 0.590431, -0.807088, 30, 255, 1),
(99945313, 211454, 870, 2575.8, 2323.8, 694.35, 0.11, 0.054972, 0.998488, 30, 255, 1),
(99945314, 211454, 870, 2626.6, 2343.6, 690.40, 1.48, 0.674288, 0.738469, 30, 255, 1),
(99945315, 211454, 870, 2585.9, 2421.5, 776.29, 2.85, 0.989391, 0.145280, 30, 255, 1),
(99945316, 211454, 870, 2550.3, 2382.4, 777.61, 4.22, 0.858118, -0.513453, 30, 255, 1),
(99945317, 211454, 870, 2544.6, 2386.3, 775.03, 5.59, 0.339695, -0.940536, 30, 255, 1),
(99945318, 211454, 870, 2565.8, 2440.1, 767.85, 0.68, 0.333487, 0.942755, 30, 255, 1),
(99945319, 211454, 870, 2531.4, 2412.7, 760.49, 2.05, 0.854714, 0.519099, 30, 255, 1),
(99945320, 211454, 870, 2805.5, 2447.7, 663.86, 3.42, 0.990327, -0.138755, 30, 255, 1),
(99945321, 211454, 870, 2777.9, 2458.1, 680.23, 4.79, 0.679142, -0.734007, 30, 255, 1),
(99945322, 211454, 870, 2727.6, 2604.8, 814.95, 6.16, 0.061554, -0.998104, 30, 255, 1),
(99945323, 211454, 870, 2716.6, 2605.8, 815.91, 1.25, 0.585097, 0.810963, 30, 255, 1),
(99945324, 211454, 870, 2725.6, 2592.8, 820.05, 2.62, 0.966185, 0.257850, 30, 255, 1),
(99945325, 211454, 870, 2708.6, 2600.8, 820.18, 0.45, 0.223106, 0.974794, 30, 255, 1),
(99945246, 211456, 870, 2509.0, 2480.9, 767.46, 1.63, 0.727726, 0.685868, 30, 255, 1),
(99945247, 211456, 870, 2525.4, 2410.8, 758.13, 5.46, 0.400069, -0.916485, 30, 255, 1),
(99945248, 211456, 870, 2796.2, 2349.3, 595.96, 3.24, 0.998790, -0.049184, 30, 255, 1),
(99945249, 211456, 870, 2569.3, 2316.8, 693.95, 4.0, 0.909297, -0.416147, 30, 255, 1),
(99945250, 211456, 870, 2552.7, 2380.7, 776.73, 6.24, 0.021591, -0.999767, 30, 255, 1),
(99945251, 211456, 870, 2462.7, 2366.7, 685.19, 1.67, 0.741297, 0.671178, 30, 255, 1),
(99945252, 211456, 870, 2778.6, 2350.7, 599.28, 3.36, 0.994043, -0.108987, 30, 255, 1),
(99945253, 211456, 870, 2564.3, 2441.8, 766.22, 0.95, 0.457338, 0.889293, 30, 255, 1),
(99945254, 211456, 870, 2757.6, 2273.4, 583.91, 4.84, 0.660581, -0.750755, 30, 255, 1),
(99945255, 211456, 870, 2784.7, 2341.2, 595.52, 0.01, 0.005000, 0.999988, 30, 255, 1),
(99945256, 211456, 870, 2806.3, 2283.6, 591.02, 5.16, 0.532535, -0.846408, 30, 255, 1),
(99945257, 211456, 870, 2586.2, 2417.4, 774.39, 5.31, 0.467617, -0.883931, 30, 255, 1),
(99945258, 211456, 870, 2669.0, 2358.7, 610.47, 5.16, 0.532535, -0.846408, 30, 255, 1),
(99945259, 211456, 870, 2781.5, 2457.8, 678.77, 0.52, 0.257081, 0.966390, 30, 255, 1),
(99945260, 211456, 870, 2746.7, 2488.8, 698.57, 1.7, 0.751280, 0.659983, 30, 255, 1),
(99945261, 211456, 870, 2802.7, 2450.3, 666.57, 4.5, 0.778073, -0.628174, 30, 255, 1),
(99945262, 211456, 870, 2577.7, 2322.9, 693.38, 0.61, 0.300293, 0.953847, 30, 255, 1),
(99945263, 211456, 870, 2544.9, 2375.7, 776.28, 3.02, 0.998152, 0.060759, 30, 255, 1),
(99945264, 211456, 870, 2462.6, 2376.0, 685.79, 2.94, 0.994924, 0.100626, 30, 255, 1),
(99945265, 211456, 870, 2769.3, 2269.9, 582.05, 6.0, 0.141120, -0.989992, 30, 255, 1),
(99945266, 211456, 870, 2545.4, 2385.3, 775.83, 3.68, 0.963983, -0.265964, 30, 255, 1),
(99945267, 211456, 870, 2676.8, 2364.4, 613.13, 5.38, 0.436399, -0.899753, 30, 255, 1),
(99945268, 211456, 870, 2787.1, 2351.4, 598.79, 1.91, 0.816314, 0.577609, 30, 255, 1),
(99945269, 211456, 870, 2770.6, 2451.3, 680.77, 4.96, 0.614374, -0.789015, 30, 255, 1),
(99945270, 211456, 870, 2639.3, 2424.4, 704.04, 2.62, 0.966185, 0.257850, 30, 255, 1),
(99945271, 211456, 870, 2561.4, 2433.7, 764.91, 5.76, 0.258619, -0.965979, 30, 255, 1),
(99945272, 211456, 870, 2623.0, 2344.1, 691.98, 0.57, 0.281157, 0.959662, 30, 255, 1),
(99945273, 211456, 870, 2603.6, 2476.4, 834.33, 5.19, 0.519779, -0.854301, 30, 255, 1),
(99945274, 211456, 870, 2800.1, 2442.5, 666.07, 1.31, 0.609159, 0.793048, 30, 255, 1),
(99945275, 211456, 870, 2661.2, 2448.1, 741.13, 3.41, 0.991008, -0.133801, 30, 255, 1),
(99945276, 211526, 870, 4480.7, 1138.3, 32.82, 3.3, 0.996865, -0.079121, 20, 255, 1),
(99945277, 211526, 870, 4370.7, 1103.9, 111.87, 0.99, 0.475032, 0.879969, 20, 255, 1),
(99945278, 211526, 870, 4318.9, 1078.0, 109.63, 5.23, 0.502591, -0.864525, 20, 255, 1),
(99945279, 211526, 870, 4597.3, 1153.9, 2.44, 1.96, 0.830497, 0.557023, 20, 255, 1),
(99945280, 211526, 870, 4483.4, 1146.9, 30.67, 1.95, 0.827702, 0.561168, 20, 255, 1),
(99945281, 211526, 870, 4315.3, 1072.6, 106.56, 0.48, 0.237703, 0.971338, 20, 255, 1),
(99945282, 211526, 870, 4593.5, 1155.1, 2.67, 1.92, 0.819192, 0.573520, 20, 255, 1),
(99945283, 211526, 870, 4374.2, 1102.6, 111.5, 2.93, 0.994409, 0.105599, 20, 255, 1),
(99945284, 211526, 870, 4309.7, 1074.1, 109.93, 4.49, 0.781204, -0.624275, 20, 255, 1),
(99945285, 211526, 870, 4313.7, 1067.5, 103.27, 2.26, 0.904412, 0.426660, 20, 255, 1),
(99945286, 211594, 870, 3643.8, 1785.4, 743, 3.1, 0.999784, 0.020795, 120, 255, 1),
(99945287, 211545, 870, 4227.9, 649.6, 112.73, 0, 0.000000, 1.000000, 120, 255, 1),
(99945288, 211530, 870, 2762, 875.6, 558.28, 4.31, 0.834152, -0.551535, 120, 255, 1),
(99945289, 212903, 870, 3563.6, 1706, 847.41, 2.2, 0.891207, 0.453596, 30, 255, 1);

DELETE FROM `creature` WHERE `guid` IN (99998530, 99998531, 99998532, 99998533);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998530, 60757, 870, 4227.1, 643.4, 113.24, 1.6, 120, 0, 0),
(99998531, 60022, 870, 3577.4, 1827.5, 877.6, 0, 30, 0, 0),
(99998532, 59452, 870, 2947, 1961, 643.0, 4.5, 120, 0, 0),
(99998533, 59894, 870, 2950, 1944, 643.66, 2, 120, 0, 0);

DELETE FROM `smart_scripts` WHERE (`source_type`=0 AND `entryorguid` IN (59408, 59419, 59896, 59898, 60022)) OR (`source_type`=1 AND `entryorguid` IN (211530, 211545, 211686));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(59408, 0, 0, 1, 64, 0, 0, 0, 0, 56, 80307, 1, 7, 0, 'Dead Packer - Searched - Hands over a Grummlepack'),
(59408, 0, 1, 0, 61, 0, 0, 0, 0, 41, 1000, 0, 1, 0, 'Dead Packer - Searched - Gone'),
(59896, 0, 0, 1, 64, 0, 0, 0, 0, 56, 80307, 1, 7, 0, 'Dead Packer - Searched - Hands over a Grummlepack'),
(59896, 0, 1, 0, 61, 0, 0, 0, 0, 41, 1000, 0, 1, 0, 'Dead Packer - Searched - Gone'),
(59898, 0, 0, 1, 64, 0, 0, 0, 0, 56, 80307, 1, 7, 0, 'Dead Packer - Searched - Hands over a Grummlepack'),
(59898, 0, 1, 0, 61, 0, 0, 0, 0, 41, 1000, 0, 1, 0, 'Dead Packer - Searched - Gone'),
(59419, 0, 0, 0, 64, 0, 0, 0, 0, 33, 59419, 0, 7, 0, 'Chomp Chomp - Clicked - Quest credit'),
(60022, 0, 0, 0, 60, 0, 1000, 1000, 1000, 33, 60022, 0, 18, 20, 'Neverrest Caravan - Every 1 s, players within 20 yd - Quest credit'),
(211530, 1, 0, 0, 64, 1, 0, 0, 0, 56, 80311, 1, 7, 0, 'Yaungol Oil Derrick - Tapped - Filled Oil Vial'),
(211545, 1, 0, 0, 64, 1, 0, 0, 0, 33, 60883, 0, 7, 0, 'Incense of Life - Lit - Quest credit'),
(211686, 1, 0, 1, 64, 1, 0, 0, 0, 33, 60120, 0, 7, 0, 'Grummle Gear - Clicked - Quest credit'),
(211686, 1, 1, 0, 61, 0, 0, 0, 0, 41, 500, 0, 1, 0, 'Grummle Gear - Clicked - Taken');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND ((`SourceId`=0 AND `SourceEntry` IN (59408, 59419, 59896, 59897, 59898)) OR (`SourceId`=1 AND `SourceEntry` IN (211530, 211545, 211686)));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 59408, 0, 0, 47, 0, 30600, 8, 0, 0, 'Dead Packer - while the quest needs it'),
(22, 1, 59896, 0, 0, 47, 0, 30600, 8, 0, 0, 'Dead Packer - while the quest needs it'),
(22, 1, 59897, 0, 0, 47, 0, 30600, 8, 0, 0, 'Dead Packer - while the quest needs it'),
(22, 1, 59898, 0, 0, 47, 0, 30600, 8, 0, 0, 'Dead Packer - while the quest needs it'),
(22, 1, 59419, 0, 0, 47, 0, 30612, 8, 0, 0, 'Chomp Chomp - while the quest needs it'),
(22, 1, 211530, 1, 0, 47, 0, 30614, 8, 0, 0, 'Yaungol Oil Derrick - while the quest needs it'),
(22, 1, 211545, 1, 0, 47, 0, 30820, 8, 0, 0, 'Incense of Life - while the quest needs it'),
(22, 1, 211686, 1, 0, 47, 0, 30610, 8, 0, 0, 'Grummle Gear - while the quest needs it');

-- Vol'jin beside Admiral Taylor at Binan Village and Garrosh Hellscream beside Ur-Bataar's challenge (30514) belong to the Horde's story: they do not fight the players or the quest givers.
UPDATE `creature_template` SET `unit_flags`=768 WHERE `entry` IN (68023, 68496);

-- Lao-Chin's Gambit (30994): Suna Silentstrike on the wall offers a kite down to Lao-Chin the Iron Belly at its foot. The flight is not scripted:
-- the option puts the player there. Her answer to the option is in bots_2_data_six_maps_smart_scripts.sql.
UPDATE `creature_template` SET `npcflag`=3 WHERE `entry`=61454;
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=61454;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(61454, 10061454);
DELETE FROM `gossip_menu` WHERE `MenuID`=10061454;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10061454, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10061454;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(10061454, 10061454, 0, 'Take the kite down to Lao-Chin.');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10061454 AND `SourceEntry`=0 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10061454, 0, 0, 0, 47, 0, 30994, 8, 0, 0, 'Suna Silentstrike - while the quest needs it');

-- The Snackrifice (30608): a click frees an Imprisoned Grummle, who runs off for a while. It Takes A Village (30944): a click relieves a
-- defender, who rests for a while. Fisherman's Tale (30935): Shin Whispercloud's option takes the player to Zouchin Province; the flight is not
-- scripted. Shin's and the villagers' answers are in bots_2_data_six_maps_smart_scripts.sql.
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry` IN (60012, 61554);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=60012;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=60012;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(60012, 0, 0, 1, 64, 33, 60012, 7, 'Imprisoned Grummle - Clicked - Quest credit'),
(60012, 0, 1, 0, 61, 41, 1000, 1, 'Imprisoned Grummle - Clicked - Runs off');
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=61380;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(61380, 10061380);
DELETE FROM `gossip_menu` WHERE `MenuID`=10061380;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10061380, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10061380;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(10061380, 10061380, 0, 'Take me to Zouchin Province.');
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=10061380 AND `SourceEntry`=0 AND `SourceId`=0) OR (`SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (60012, 61554) AND `SourceId`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10061380, 0, 0, 0, 47, 0, 30935, 8, 0, 0, 'Shin Whispercloud - while the quest needs it'),
(22, 1, 60012, 0, 0, 47, 0, 30608, 8, 0, 0, 'Imprisoned Grummle - while the quest needs it'),
(22, 1, 61554, 0, 0, 47, 0, 30944, 8, 0, 0, 'Zouchin Villager - while the quest needs it');

-- Emergency Care (30794): Sage Liao's Belongings, with the draught that heals him, stand in his hut.
DELETE FROM `gameobject` WHERE `guid`=99945327;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945327, 211510, 870, 4720.5, 1019.5, 7.74, 1.4, 0.644218, 0.764842, 20, 255, 1);

-- Where are My Reinforcements? (30993): Ban's Balloon beside Ban Bearheart takes the player to the Shado-Pan Monastery; the flight is not
-- scripted. Its answer is in bots_2_data_six_maps_smart_scripts.sql.
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=63603;
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=63603;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(63603, 10063603);
DELETE FROM `gossip_menu` WHERE `MenuID`=10063603;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10063603, 16777215);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=10063603;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(10063603, 10063603, 0, 'Ride the balloon to the Shado-Pan Monastery.');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10063603 AND `SourceEntry`=0 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10063603, 0, 0, 0, 47, 0, 30993, 8, 0, 0, 'Ban''s Balloon - while the quest needs it');

-- Lucky Yakshoe (30605): Mok Mok can be fought.
UPDATE `creature_template` SET `unit_flags`=0 WHERE `entry`=60008;

-- Barrels of Fun (30651): Explosives Barrels stand beside the three oil rigs of Fire Camp Ordo; a barrel set down within 30 yd of a rig destroys it
-- for the player. The rig's own explosion is not scripted.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99945330 AND 99945338;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945330, 211312, 870, 2314, 1629, 507.94, 0.0, 0.000000, 1.000000, 20, 255, 1),
(99945331, 211312, 870, 2307, 1634, 507.95, 0.7, 0.342898, 0.939373, 20, 255, 1),
(99945332, 211312, 870, 2310.9, 1632, 507.92, 1.4, 0.644218, 0.764842, 20, 255, 1),
(99945333, 211312, 870, 2330, 1737, 508.2, 2.1, 0.867423, 0.497571, 20, 255, 1),
(99945334, 211312, 870, 2327, 1740, 508.16, 2.8, 0.985450, 0.169967, 20, 255, 1),
(99945335, 211312, 870, 2323.8, 1737, 508.16, 3.5, 0.983986, -0.178246, 20, 255, 1),
(99945336, 211312, 870, 2235.8, 1751, 493.65, 4.2, 0.863209, -0.504846, 20, 255, 1),
(99945337, 211312, 870, 2239, 1754, 493.64, 4.9, 0.637765, -0.770231, 20, 255, 1),
(99945338, 211312, 870, 2232, 1753, 493.5, 5.6, 0.334988, -0.942222, 20, 255, 1);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=60095;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=60095;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(60095, 0, 0, 0, 54, 33, 60096, 7, 'Explosives Barrel - Set down at the Eastern Oil Rig - Quest credit'),
(60095, 0, 1, 0, 54, 33, 60098, 7, 'Explosives Barrel - Set down at the Southern Oil Rig - Quest credit'),
(60095, 0, 2, 0, 54, 33, 60099, 7, 'Explosives Barrel - Set down at the Western Oil Rig - Quest credit'),
(60095, 0, 3, 0, 54, 41, 3000, 1, 'Explosives Barrel - Set down - Gone after 3 s');

-- The Burlap Trail: To Burlap Waystation (30592): coming to the grummles at the Burlap Waystation credits the escort; the walk with the packers is
-- not scripted.
DELETE FROM `creature` WHERE `guid`=99998534;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99998534, 59593, 870, 0, 2791, 1602, 653.78, 1.2, 120, 0, 0);
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=-99998534;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `target_type`, `target_param1`, `comment`) VALUES
(-99998534, 0, 0, 0, 60, 0, 1000, 1000, 1000, 33, 59527, 18, 20, 'Grummle Trail Guide at the waystation - Every 1 s, players within 20 yd - Quest credit');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry` IN (60095, -99998534) AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 60095, 0, 0, 29, 1, 60096, 30, 0, 0, 'Explosives Barrel - at the Eastern Oil Rig'),
(22, 2, 60095, 0, 0, 29, 1, 60098, 30, 0, 0, 'Explosives Barrel - at the Southern Oil Rig'),
(22, 3, 60095, 0, 0, 29, 1, 60099, 30, 0, 0, 'Explosives Barrel - at the Western Oil Rig');

-- Round 'Em Up (30575): a click on a yak rounds it up, and it trots home; that it follows the player to Farmhand Bo is not scripted.
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=59611;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=59611;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(59611, 0, 0, 1, 64, 33, 59611, 7, 'Captured Yak - Clicked - Quest credit'),
(59611, 0, 1, 0, 61, 41, 2000, 1, 'Captured Yak - Clicked - Trots home');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceEntry`=59611 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 59611, 0, 0, 47, 0, 30575, 8, 0, 0, 'Captured Yak - while the quest needs it');

-- Unbelievable! (30752): the sentinel at the monastery's gate answers the demand, and that credits the quest; his answer is in
-- bots_2_data_six_maps_smart_scripts.sql.
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=62220;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(62220, 13843);
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`=15 AND `SourceGroup`=13843) OR (`SourceTypeOrReferenceId`=22 AND `SourceEntry`=62220 AND `SourceId`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 13843, 0, 0, 0, 47, 0, 30752, 8, 0, 0, 'Shado-Pan Sentinel - while the quest needs it');
