-- The spawn stands on the platform floor the navmesh covers, not under it.

DELETE FROM `creature` WHERE `guid`=99482581;
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482581, 244443, 1, 8710.28, -4912.53, 18.98, 1.23861, 300);
