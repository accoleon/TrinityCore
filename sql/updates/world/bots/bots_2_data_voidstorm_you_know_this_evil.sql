-- You Know This Evil? (91967): Magister Umbric stands with the Vanguard that holds him. Point: Zygor, UiMap 2393 45.55 36.58,
-- z from the navmesh. Estimate: the orientation.

DELETE FROM `creature` WHERE `guid`=99863020;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99863020, 249272, 0, 9088.8, -4613.4, 22.61, 3.1, 120, 0, 0);

UPDATE `creature_template` SET `npcflag`=`npcflag`|1 WHERE `entry`=249272;
