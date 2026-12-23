-- The Isle of Quel'Danas of the Midnight introduction (map 2858).

-- Three wounded defenders stand on the plaza, not under its floor.
UPDATE `creature` SET `position_z` = 53.81 WHERE `guid` IN (99400769, 99400771) AND `id` = 238756;
UPDATE `creature` SET `position_z` = 53.81 WHERE `guid` = 99400772 AND `id` = 239455;

-- Every character of the introduction kills the same named targets: they are back within a minute, the counted enemies within two.
UPDATE `creature` SET `spawntimesecs` = 60 WHERE `map` = 2858 AND `spawntimesecs` > 60 AND `id` IN (240478, 240598, 240600, 240601, 240892, 246317);
UPDATE `creature` SET `spawntimesecs` = 60 WHERE `map` = 2858 AND `spawntimesecs` > 60 AND `id` IN (240915, 240921, 240950, 240958, 240963, 240965, 241012);
UPDATE `creature` SET `spawntimesecs` = 120 WHERE `map` = 2858 AND `spawntimesecs` > 120
  AND `id` IN (238186, 238855, 238856, 238872, 241617, 244047, 244053, 245706, 245707, 259731);

-- The defenders and civilians a character rouses vanish with the click: every character of the introduction needs a dozen.
UPDATE `creature` SET `spawntimesecs` = 60 WHERE `map` = 2858 AND `spawntimesecs` > 60
  AND `id` IN (238756, 239455, 240543, 240068, 240073, 240074, 240075, 240125, 240152, 240156);

-- Five of the civilians stand in a house whose door the navmesh does not open: they flee in the street with the others.
UPDATE `creature` SET `position_x` = 11004.0, `position_y` = -4181.5, `position_z` = 17.46 WHERE `guid` = 99400780 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 10994.5, `position_y` = -4183.0, `position_z` = 17.46 WHERE `guid` = 99400785 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 11001.5, `position_y` = -4177.5, `position_z` = 17.46 WHERE `guid` = 99400786 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 10990.5, `position_y` = -4176.5, `position_z` = 17.46 WHERE `guid` = 99400789 AND `map` = 2858;
UPDATE `creature` SET `position_x` = 10999.0, `position_y` = -4171.5, `position_z` = 17.46 WHERE `guid` = 99400803 AND `map` = 2858;

-- The rescued civilians come back as fast as their spawns say, not on the 300 s their despawn forced.
UPDATE `smart_scripts` SET `action_param2` = 60 WHERE `entryorguid` IN (240074, 240152, 240156, 240543) AND `source_type` = 0 AND `action_type` = 41 AND `action_param2` = 300;
