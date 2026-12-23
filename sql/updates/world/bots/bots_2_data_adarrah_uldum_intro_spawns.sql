-- spawn Adarrah 44833 (Tanaris, giver of 27003 'Easy Money', ender of 28557/28558) and
-- Adarrah 46873 (Uldum, ender of 27003). Positions: wowhead g_mapperData; z = `.bots position`
-- "ground: vmap" measured on the slice at (x, y). Phase 0 / group 0 as every neighbour.
-- Guids 99307613..99307614 are above the block's max (99307612).
-- Adarrah 44833, quest 27003 giver / 28557+28558 ender, Thistleshrub Valley; z 8.88 vmap (nearest spawn 9.00); faces NW toward the guide's approach
-- Adarrah 46873, quest 27003 ender, Uldum; z 13.64 vmap (spawn-scout 13.24, Adarrah 48028 13.33); faces south toward the 48028 group

DELETE FROM `creature` WHERE `guid` IN (99307613, 99307614);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99307613, 44833, 1, -8925.12, -2255.1, 8.88, 2.356),
(99307614, 46873, 1, -10993.89, -1249.81, 13.64, 4.712);
