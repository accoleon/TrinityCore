-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) lie on the low candle shelf of the
-- arena, the step between the arena floor (522.1) and the terrace (530.0), as in retail: three to each of the four
-- diagonal walls (south-east, north-east, south-west, north-west), laid straight along the wall in the gaps between its
-- candles and its broken sarcophagus; the stair walls and the entrance hold none. Each wall's shelf edge is a straight
-- line fitted to the navigation heights (the 526 yd contour); a sarcophagus stands on that line at 526.3, its long axis
-- (model y) along the wall, facing the well. The east and west walls mirror each other across the arena's axis; the
-- north walls' shelves are shorter, so their third sarcophagus fills the candle gap next to the first.
-- The shelf has no collision in the client: a sarcophagus with gravity drops through it to the floor below, so it is
-- sessile (rooted, gravity off) and keeps its spawn height.
-- south-east
-- north-east
-- south-west
-- north-west

DELETE FROM `creature` WHERE `guid` IN (99830001, 99830002, 99830003, 99830004, 99830005, 99830006, 99830007, 99830008, 99830009, 99830010, 99830011, 99830012);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `curHealthPct`, `StringId`) VALUES
(99830001, 261542, 3004, '14,15,16,17', 178.12, -45.78, 526.3, 0.8891, 604800, 100, ''),
(99830002, 261542, 3004, '14,15,16,17', 162.98, -33.49, 526.3, 0.8891, 604800, 100, ''),
(99830003, 261542, 3004, '14,15,16,17', 155.45, -27.38, 526.3, 0.8891, 604800, 100, ''),
(99830004, 261542, 3004, '14,15,16,17', 234.17, -46.57, 526.3, 2.2407, 604800, 100, ''),
(99830005, 261542, 3004, '14,15,16,17', 239.89, -42.04, 526.3, 2.2407, 604800, 100, ''),
(99830006, 261542, 3004, '14,15,16,17', 249.46, -34.47, 526.3, 2.2407, 604800, 100, ''),
(99830007, 261542, 3004, '14,15,16,17', 177.8, 45.81, 526.3, 5.3875, 604800, 100, ''),
(99830008, 261542, 3004, '14,15,16,17', 162.58, 33.62, 526.3, 5.3875, 604800, 100, ''),
(99830009, 261542, 3004, '14,15,16,17', 155.01, 27.56, 526.3, 5.3875, 604800, 100, ''),
(99830010, 261542, 3004, '14,15,16,17', 234.49, 46.61, 526.3, 4.0488, 604800, 100, ''),
(99830011, 261542, 3004, '14,15,16,17', 240.24, 42.11, 526.3, 4.0488, 604800, 100, ''),
(99830012, 261542, 3004, '14,15,16,17', 249.85, 34.59, 526.3, 4.0488, 604800, 100, '');

DELETE FROM `creature_template_difficulty` WHERE `Entry`=261542;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `HealthScalingExpansion`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `StaticFlags1`) VALUES
(261542, 0, 11, 344781, 1074004992, 6, 256);
