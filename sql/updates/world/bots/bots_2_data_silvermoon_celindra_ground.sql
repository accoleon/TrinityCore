-- - Silvermoon hub: Archmage Celindra (261304) spawn 11800212 was authored
-- at the z of a *drifted* floor-probe landing (up to 2.4 yd east of her pin), not of
-- the surface at her own x,y. At 8564.36 -4817.12 the only player-collidable floor is
-- the terrace at 45.650917: a character teleported to her authored 71.7624 falls 26 yd
-- to it, and INTERACTTARGET from the nearest other standable surface (8565.28 -4818.04
-- 71.559, 1.32 yd away) is refused. Keep the retail x,y; take z from the standable
-- surface at that x,y (the terrace), measured land-from-above (z=95/90/71.7624/60 all
-- settle at 45.650917 on her x,y).

DELETE FROM `creature` WHERE `guid`=11800212;
INSERT INTO `creature` (`guid`, `id`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `VerifiedBuild`) VALUES
(11800212, 261304, 15969, 16082, 8564.36, -4817.12, 45.650917, 66198);
