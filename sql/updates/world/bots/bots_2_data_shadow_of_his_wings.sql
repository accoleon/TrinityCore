-- The Shadow of His Wings (65691), The Waking Shores: the two objects beside the cave floor that strengthen the player
-- against Cygenoth (Fate Barrier, Twilight Strength).

DELETE FROM `gameobject` WHERE `guid` IN (99816673, 99816674);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99816673, 381397, 2444, 2889.82, 1862.14, 110.438, 0, 0, 1, 60, 255, 1),
(99816674, 381281, 2444, 2903.77, 1893.99, 111.415, 6.27753, -0.00282669, 0.999996, 60, 255, 1);
