-- The Sizzling Kegs stand at their quest's POI points on the floor under the fuse beams; their use spells give the
-- quest's kill credit.

DELETE FROM `gameobject` WHERE `guid` IN (99885000, 99885001, 99885002, 99885003);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99885000, 422147, 2552, 2708, -4728, 69.29, 1, 300, 255, 1),
(99885001, 446634, 2552, 2733, -4705, 69.31, 1, 300, 255, 1),
(99885002, 446635, 2552, 2763, -4696, 69.19, 1, 300, 255, 1),
(99885003, 446636, 2552, 2768, -4729, 69.18, 1, 300, 255, 1);
