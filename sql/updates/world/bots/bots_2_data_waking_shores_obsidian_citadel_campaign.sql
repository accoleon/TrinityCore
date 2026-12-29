-- The Courage of One's Convictions (65939) and A Shattered Past (66055), Obsidian Citadel: the citadel has two populations. The
-- campaign's Qalashi are the ones the addon names for 65939 (Necksnapper, Boltthrower, Flamelobber, Flametamer, Crustshaper,
-- Skullhauler 190116; ContentTuning 2151 and 2289, no elites), and retail footage of Taking the Walls shows them in the courtyard.
-- The others have ContentTuning 2287 and 2305, the tuning by item level of the content for the maximum level, and nearly all of them
-- are elites that Wowhead lists at level 70 only. A player sees one of the two: the campaign's until Restoring the Faith (66057),
-- the last quest that stays in the citadel, is rewarded, and the others from then on.
-- Estimates: the quest at which it changes, and the campaign creatures' positions (where the other population stands, in pairs),
-- faction (the other Qalashi's) and respawn times.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry` IN (182815, 186892, 187366, 187599, 187600, 187602, 187813, 187867, 187908, 187919, 187923, 189734, 189768, 190079, 190116, 190983, 191597, 195187, 196336, 196772, 199298);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 186892, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 189734, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 189768, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 190079, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 190116, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 191597, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 195187, 0, 0, 47, 0, 66057, 64, 0, '', 1, 'Obsidian Citadel, campaign - seen until 66057 is rewarded'),
(32, 5, 182815, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187366, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187599, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187600, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187602, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187813, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187867, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187908, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187919, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 187923, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 190983, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 196336, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 196772, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded'),
(32, 5, 199298, 0, 0, 47, 0, 66057, 64, 0, '', 0, 'Obsidian Citadel, maximum level - seen once 66057 is rewarded');

DELETE FROM `creature` WHERE `guid` BETWEEN 99580400 AND 99580449;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99580400, 186892, 2444, 13644, 13717, 2221.8, 2344.1, 155.5, 5.2, 90),
(99580401, 190079, 2444, 13644, 13717, 2224.8, 2345.6, 155.5, 5.2, 90),
(99580402, 191597, 2444, 13644, 13717, 2288.1, 2328.6, 155.6, 3.1, 90),
(99580403, 189734, 2444, 13644, 13717, 2291.1, 2330.1, 155.6, 3.1, 90),
(99580404, 190116, 2444, 13644, 14012, 2200.4, 2370.9, 155.6, 5.5, 90),
(99580405, 189768, 2444, 13644, 14012, 2203.4, 2372.4, 155.6, 5.5, 90),
(99580406, 186892, 2444, 13644, 14012, 2237.8, 2429.6, 155.6, 0.67, 90),
(99580407, 195187, 2444, 13644, 14012, 2240.8, 2431.1, 155.6, 0.67, 90),
(99580408, 186892, 2444, 13644, 13941, 2252.6, 2405.8, 155.4, 4.7, 90),
(99580409, 190079, 2444, 13644, 14012, 2252.1, 2449.7, 158.7, 4.7, 90),
(99580410, 191597, 2444, 13644, 14012, 2255.1, 2451.2, 158.7, 4.7, 90),
(99580411, 189734, 2444, 13644, 14012, 2301.4, 2412.9, 158.7, 3.9, 90),
(99580412, 190116, 2444, 13644, 14012, 2304.4, 2414.4, 158.7, 3.9, 90),
(99580413, 189768, 2444, 13644, 14012, 2326, 2398.1, 158.7, 3.6, 90),
(99580414, 186892, 2444, 13644, 14012, 2299.7, 2345.7, 157.1, 3.6, 90),
(99580415, 195187, 2444, 13644, 14012, 2302.7, 2347.2, 157.1, 3.6, 90),
(99580416, 186892, 2444, 13644, 14012, 2238.3, 2261.2, 155.6, 1.4, 90),
(99580417, 190079, 2444, 13644, 14012, 2241.3, 2262.7, 155.6, 1.4, 90),
(99580418, 191597, 2444, 13644, 13717, 2204.3, 2298.8, 136.9, 3.1, 90),
(99580419, 189734, 2444, 13644, 13717, 2182.9, 2309.5, 136.9, 4.2, 90),
(99580420, 190116, 2444, 13644, 13717, 2157, 2425.2, 174, 3.8, 90),
(99580421, 189768, 2444, 13644, 13717, 2124.1, 2473.8, 174, 4.4, 90),
(99580422, 186892, 2444, 13644, 13941, 2293.6, 2503.1, 211.7, 1.6, 60),
(99580423, 195187, 2444, 13644, 13941, 2296.6, 2504.6, 211.7, 1.6, 60),
(99580424, 186892, 2444, 13644, 13941, 2336.4, 2530.4, 211.6, 3.1, 60),
(99580425, 190079, 2444, 13644, 13941, 2339.4, 2531.9, 211.6, 3.1, 60),
(99580426, 191597, 2444, 13644, 13941, 2329.5, 2543.8, 211.7, 3.3, 60),
(99580427, 189734, 2444, 13644, 13941, 2332.5, 2545.3, 211.7, 3.3, 60),
(99580428, 190116, 2444, 13644, 13717, 2363.5, 2500.4, 216, 2.8, 60),
(99580429, 189768, 2444, 13644, 13717, 2366.5, 2501.9, 216, 2.8, 60),
(99580430, 186892, 2444, 13644, 14012, 2424.7, 2475.5, 216, 6, 60),
(99580431, 195187, 2444, 13644, 14012, 2427.7, 2477.0, 216, 6, 60);
