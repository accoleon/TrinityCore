-- Dragon Isles spawn pack (guids 99000002..99037263): the pack deletes and re-inserts its whole creature and
-- creature_addon range whenever it is re-applied, which restores every pack spawn a later world update removed
-- and resets every entry, position and addon a later world update changed. This re-applies those removals and
-- changes after the pack. Every statement is idempotent.
-- Hostile pack spawns with no retail spawn point of the same creature within 60 yards.
-- Pack spawns within 3 yards of another spawn of the same creature.
-- Pack spawns duplicating a retail spawn point already held by a spawn outside the pack.
-- Wild Coast proto-whelp and proto-drake pack spawns with no retail spawn point within 15 yards.
-- Pack spawns that are wave or event creatures rather than standing spawns.
-- Pack spawn pairs whose entries are swapped against their retail points.
-- Corpse look on the pack's corpse spawns.
-- Pack spawns moved to the guide's points.

DELETE FROM `creature` WHERE `guid` IN (99030170, 99030182, 99030424, 99030425, 99030428, 99030429, 99030430);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99030170, 186933, 2444, 2253.47, 2315.47, 163.108, 3.68299, 300),
(99030182, 196265, 2444, 2244.57, 2544.04, 216.051, 0.131943, 300),
(99030424, 186197, 2444, -3657.51, 3519.11, 195.814, 4.33351, 300),
(99030425, 188853, 2444, -3620.73, 3463.69, 198.367, 2.77842, 300),
(99030428, 196493, 2444, -3688.2, 3844.3, 132.7, 5.4, 300),
(99030429, 196492, 2444, -3715.7, 3755, 155.92, 0.8, 300),
(99030430, 186194, 2444, -3662.7, 3816, 134.21, 3.6, 60);

DELETE FROM `creature_addon` WHERE `guid` IN (99030424, 99030425, 99030426);
INSERT INTO `creature_addon` (`guid`, `VisFlags`, `auras`) VALUES
(99030424, 4, '130966'),
(99030425, 4, '130966'),
(99030426, 4, '130966');
