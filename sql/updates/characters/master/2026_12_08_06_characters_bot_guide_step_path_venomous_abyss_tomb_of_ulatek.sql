-- The Venomous Abyss guide (zygor 'Dungeon Guides\\Midnight Raids\\Venomous Abyss'): the walks of The Tomb of Ula'tek's
-- orders. The Coiled Altar (bot_guide_step 260949 Zul'jan, 260950 Hex Lord Malacrass) lies past the altar's west bridge
-- and Ula'tek (260970) past its east bridge, both bot_nav_link walk links; each walk follows the link's two mouths, then
-- the boss's floor (dev-tools/nav-links --routes: every pair FOLLOWABLE, at most 46 polygons).
-- No loc_uimap: each waypoint is judged in 2D on the floor nearest the bot.
DELETE FROM `bot_guide_step_path` WHERE `step_id` IN (260949, 260950, 260970);
INSERT INTO `bot_guide_step_path` (`step_id`, `idx`, `map_id`, `x`, `y`, `loc_uimap`) VALUES
(260949, 0, 3004, 1071.0, 0.0, NULL),
(260949, 1, 3004, 1112.0, 0.0, NULL),
(260950, 0, 3004, 1071.0, 0.0, NULL),
(260950, 1, 3004, 1112.0, 0.0, NULL),
(260970, 0, 3004, 1203.0, 0.0, NULL),
(260970, 1, 3004, 1245.0, 0.0, NULL);
