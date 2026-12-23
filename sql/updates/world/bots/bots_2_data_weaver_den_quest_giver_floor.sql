-- A quest giver that a guide step turns in to stands on a floor the navmesh joins to the ground: the step takes its
-- height from that spawn, and a spawn over mesh pieces cut off from the ground resolves to a floor no walk reaches.

DELETE FROM `creature` WHERE `guid`=99482341;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99482341, 237860, 2694, 1, -163.49, -276.301, 903.349, 4.7795, 300);
