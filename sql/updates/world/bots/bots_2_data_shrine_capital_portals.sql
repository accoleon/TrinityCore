-- Vale of Eternal Blossoms shrine capital portals (map 870).
-- Seven Stars -> Stormwind (template 215119), Two Moons -> Orgrimmar (template 215127).

DELETE FROM `gameobject` WHERE `guid` IN (70004601, 70004602);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(70004601, 215119, 870, 5840, 6142, 826.67, 176.67, 503.5, 1, 300, 255, 1),
(70004602, 215127, 870, 5840, 6141, 1730, 879.17, 487.1, 1, 300, 255, 1);
