-- The Trouble with Taivan (67772): spawns of the two goobers its objectives name.
-- Pelt Bundle 381535 (goober.spell 388711 Picking Up, playerCast): the user casts 388711, whose FORCE_CAST_2 makes it
-- cast 388709 Carrying Pelt Bundle (the carry aura and KILL_CREDIT 196682 -> objective 430139). Point from LoreWalker.
-- Pelt Bundle Location 381549 (goober.spell 388744 Placing, playerCast): using it gives the gameobject credit of
-- objective 431138 (SEQUENCED, so only after 430139), and 388744's REMOVE_AURA drops 388709. Point is the guide's click
-- point beside Hunter Jadar 188247.

DELETE FROM `gameobject` WHERE `guid` IN (99475000, 99475001);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99475000, 381535, 2444, -582.315, 2185.36, 435.219, 4.60117, -0.745315, 0.666713, 300, 255, 1),
(99475001, 381549, 2444, -598, 2191, 435.65, 4.60117, -0.745315, 0.666713, 300, 255, 1);
