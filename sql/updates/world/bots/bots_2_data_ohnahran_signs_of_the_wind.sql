-- Ohn'ahran Plains, Signs of the Wind 66688 (Elder Nazuun 190164): 8 wind tokens (credit 195018, spell 385526 of the objects) from
-- Fern Spores 380849, Avian Feathers 380846 and Hollow Reeds 380848. The ferns are in
-- bots_2_data_dragon_isles_lorewalker_quest_gameobjects.sql; these are the feathers and the reeds.
-- Source: the x and y are RestedXP's eight points for the quest (its "Feather" and "Hollow Reed" lines); the z is the terrain
-- height there (data/maps). Estimate: the respawn of 300 s, that of the ported ferns.

DELETE FROM `gameobject` WHERE `guid` IN (99578000, 99578001, 99578002, 99578003, 99578004, 99578005, 99578006, 99578007);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99578000, 380846, 2444, -1173.35, 3288.96, 453.73, 0, 1, 300, 255, 1),
(99578001, 380846, 2444, -1199.11, 3279.11, 456.71, 0, 1, 300, 255, 1),
(99578002, 380846, 2444, -1164.25, 3253.35, 440.5, 0, 1, 300, 255, 1),
(99578003, 380846, 2444, -1174.86, 3188.95, 418.4, 0, 1, 300, 255, 1),
(99578004, 380848, 2444, -1182.95, 3157.88, 409.91, 0, 1, 300, 255, 1),
(99578005, 380848, 2444, -1209.22, 3104.84, 410.45, 0, 1, 300, 255, 1),
(99578006, 380848, 2444, -1234.98, 3101.05, 410.7, 0, 1, 300, 255, 1),
(99578007, 380848, 2444, -1237.0, 3073.78, 410.66, 0, 1, 300, 255, 1);
