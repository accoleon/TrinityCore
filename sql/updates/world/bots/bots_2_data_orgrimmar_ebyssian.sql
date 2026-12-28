-- Ebyssian 190239 in Orgrimmar where both guides send a Horde player for The Dragon Isles Await (65435, "Meet Ebyssian in
-- Orgrimmar") and for 65437, beside the quest giver Ebyssian 184215. His spawn at the zeppelin tower stays for 65443.
-- The height is the floor's; the facing is chosen.

DELETE FROM `creature` WHERE `guid`=99936003;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99936003, 190239, 1, 14, 2046.2, -4274.6, 95.47, 4.33, 120);
