-- Save a Piece of Mind (86558): the three Shadestar Loci around The Ingress. A click casts the key spell of the object's
-- lock, which credits the locus and its hidden objective; an activated locus is gone for that player.
-- Points: quest_poi_points and Zygor, z from the navmesh. Estimate: which of the three entries stands at which point.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99863040 AND 99863042;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99863040, 524828, 2771, 1580.7, 1120.6, 17.26, 0, 0, 1, 30, 255, 1),
(99863041, 524831, 2771, 1670.2, 1277.2, 28.16, 0, 0, 1, 30, 255, 1),
(99863042, 524834, 2771, 1725, 1121, 27.77, 0, 0, 1, 30, 255, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (524828, 524831, 524834);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(32, 8, 524828, 0, 0, 48, 0, 459299, 0, 0, 0, '', 'Shadestar Locus - visible until activated'),
(32, 8, 524831, 0, 0, 48, 0, 459300, 0, 0, 0, '', 'Shadestar Locus - visible until activated'),
(32, 8, 524834, 0, 0, 48, 0, 459302, 0, 0, 0, '', 'Shadestar Locus - visible until activated');
