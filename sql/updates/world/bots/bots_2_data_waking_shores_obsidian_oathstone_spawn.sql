-- Obsidian Oathstone (gameobject 376917, quest 66049): the template has no spawn. Its spell 386796 triggers 372812,
-- which gives kill credit 189806 (objective 427311), so the spawn alone completes the objective.
-- Position: Wowhead 27.62,63.33 on UiMap 2022 converted through UiMapAssignment (Region1 52.084,-3325; Region2 5372.916,4656.25).

DELETE FROM `gameobject` WHERE `guid`=99470030;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470030, 376917, 2444, 2003, 2451.9, 176.4, 1, 300, 255, 1);
