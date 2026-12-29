-- Two Against One (91603): the Graftnode of Grief (557566) and the Graftnode of Hate (557567) on the Voidscar Arena.
-- Points: quest_poi_points. Ground z: the navmesh floor. Estimates: the facings, the respawn.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99988331 AND 99988332;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99988331, 557566, 2771, 5016, -313, -46.45, 4.4, 0.808496, -0.588501, 15, 255, 1),
(99988332, 557567, 2771, 5013, -591, -46.51, 1.9, 0.813416, 0.581683, 15, 255, 1);
