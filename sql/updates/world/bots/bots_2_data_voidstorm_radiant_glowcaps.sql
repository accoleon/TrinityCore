-- Voidstorm, 91363: six Glaring Glowcaps 246661 come from the Radiant Glowcaps 556121, whose template and loot are in the world data and
-- which stood nowhere.
-- Source: ZygorGuidesViewer names the object and its area (Voidstorm 54.11, 71.40, "tall white mushroom clusters"); the quest's own map area
-- for the objective (quest_poi_points) contains every point.
-- Estimate: each point, a few yards from a creature spawn of that area whose height it takes, and the respawn of 60 s.

DELETE FROM `gameobject` WHERE `guid` IN (99578100, 99578101, 99578102, 99578103, 99578104, 99578105, 99578106, 99578107, 99578108, 99578109);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99578100, 556121, 2771, 858, -707, -186.25, 0, 1, 60, 255, 1),
(99578101, 556121, 2771, 829.5, -672, -188.53, 0, 1, 60, 255, 1),
(99578102, 556121, 2771, 817, -752.5, -188.98, 0, 1, 60, 255, 1),
(99578103, 556121, 2771, 884.5, -727.5, -180.28, 0, 1, 60, 255, 1),
(99578104, 556121, 2771, 852.5, -773, -183.7, 0, 1, 60, 255, 1),
(99578105, 556121, 2771, 776.5, -651, -197.71, 0, 1, 60, 255, 1),
(99578106, 556121, 2771, 757.5, -628.5, -197.76, 0, 1, 60, 255, 1),
(99578107, 556121, 2771, 749.5, -671.5, -197.88, 0, 1, 60, 255, 1),
(99578108, 556121, 2771, 730.5, -671.5, -198.5, 0, 1, 60, 255, 1),
(99578109, 556121, 2771, 715, -656, -200.85, 0, 1, 60, 255, 1);
