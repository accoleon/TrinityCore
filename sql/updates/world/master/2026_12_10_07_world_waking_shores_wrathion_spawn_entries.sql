-- One Wrathion spawn stands by the citadel entrance and the other on the upper citadel; this keeps the entries on those two spawns after the Dragon Isles spawn pack re-applies.
UPDATE `creature` SET `id` = 186933 WHERE `guid` = 99030170;
UPDATE `creature` SET `id` = 196265 WHERE `guid` = 99030182;
