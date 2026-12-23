-- The giver of quest 91349 stands on the floor of the terrace, where the creatures beside it stand, not in the rock 9 yd below.
UPDATE `creature` SET `position_z` = 64.1 WHERE `guid` = 99482691 AND `id` = 247500 AND `position_z` < 60;
