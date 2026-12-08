-- The Venomous Abyss guide (zygor 'Dungeon Guides\\Midnight Raids\\Venomous Abyss'): the walk of the Sszorak order
-- (bot_guide_step 260921) from The Lost Explorers' platform. Sszorak's arena (388.6, 405.6, 528.2) is 730 yd of venom hall
-- and stairs away, past the platform's west bridge (gameobject 99138503, extended once the explorers are done) and the arena's
-- southwest causeway, both bot_nav_link walk links; a navmesh path is capped at 74 polygons, so the walk follows
-- waypoints every 10 polygons of the shortest polygon route (dev-tools/nav-links --routes: every pair FOLLOWABLE,
-- docs/evidence/i1385/run7/sszorak-route.jsonl). No loc_uimap: each waypoint is judged in 2D on the floor nearest the bot.
DELETE FROM `bot_guide_step_path` WHERE `step_id` = 260921;
INSERT INTO `bot_guide_step_path` (`step_id`, `idx`, `map_id`, `x`, `y`, `loc_uimap`) VALUES
(260921, 0, 3004, 698.6, 524.0, NULL),
(260921, 1, 3004, 698.6, 566.0, NULL),
(260921, 2, 3004, 683.1, 653.0, NULL),
(260921, 3, 3004, 608.0, 672.0, NULL),
(260921, 4, 3004, 541.5, 669.4, NULL),
(260921, 5, 3004, 424.8, 673.5, NULL),
(260921, 6, 3004, 383.4, 680.6, NULL),
(260921, 7, 3004, 340.4, 663.7, NULL),
(260921, 8, 3004, 323.4, 604.3, NULL),
(260921, 9, 3004, 320.4, 536.6, NULL),
(260921, 10, 3004, 330.4, 488.1, NULL),
(260921, 11, 3004, 326.0, 488.0, NULL),
(260921, 12, 3004, 357.0, 457.0, NULL);
