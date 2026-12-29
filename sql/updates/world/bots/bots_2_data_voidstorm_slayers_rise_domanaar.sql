-- Vidious and Ziadan of the Voidscar Arena quests: Ziadan (256796) beside Vidious (256782) at the bridge, and the end of
-- Clearing House (91606) at the Vidious (256885) on top of the Voidscar Arena. The quests they start: bots_2_data_lw_quest_relations.sql.
-- Points and roles: quest_poi_points and the Zygor rows. Ground z: the navmesh floor. Estimate: the facing.

DELETE FROM `creature` WHERE `guid` BETWEEN 99988301 AND 99988301;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988301, 256796, 2771, 3610, -315, -208.7, 2.3, 120, 0, 0);

DELETE FROM `creature_questender` WHERE (`id`, `quest`) IN ((256885, 91606));
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(256885, 91606);
