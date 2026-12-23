-- A quest giver on a floating platform stands on the platform's floor, the level the walkable mesh reaches,
-- not on the closed ground floor below it.

DELETE FROM `creature` WHERE `guid` IN (99482461, 99482471, 99482472);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482461, 241400, 1, 8384.76, -4379.34, 28.4707, 4.016, 300),
(99482471, 241490, 0, 8381.02, -4384.95, 28.4707, 4.016, 300),
(99482472, 241490, 0, 8377.27, -4384.95, 28.4707, 4.016, 300);
