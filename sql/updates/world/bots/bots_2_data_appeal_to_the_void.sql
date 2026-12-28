-- Appeal to the Void (86623): Looming Darkness, whose death completes the western ritual, stands at the western ritual as
-- the two of the other rituals do. Point: Wowhead. The Channeling Focus that calls it and its waves is not reproduced.

DELETE FROM `creature` WHERE `guid` IN (99412002);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99412002, 240585, 0, 5679.6, -4262.3, 28.11, 0.9, 300);

UPDATE `creature` SET `wander_distance`=8, `MovementType`=1 WHERE `guid`=99412002;
UPDATE `creature_template` SET `faction`=14 WHERE `entry`=240585;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=6413, `HealthModifier`=3 WHERE `Entry`=240585 AND `DifficultyID`=0;
