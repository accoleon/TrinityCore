-- Den of Nalorakk (map 2825): where the two patrolling Spirits of Hunger set out when a keystone is started. In the Warcraft Logs runs, whose
-- fight begins with the countdown of 10 s, the same place of the walk goes with the same second: 11000504 at (4301,-5077) at 28 s, (4300,-5090) at 34 s and
-- (4306,-5112) at 43 s, so it leaves the northern end (4316.6,-5015.4) at 2 to 3 s; 11000565 at (4166,-5141) at 117 s, (4176,-5154) at 130 s
-- and (4152,-5117) at 155 s, one round of 87 s after it leaves the northern end (4167,-5071.4) at about 4 s. Both paths begin at that end, with its stand.
UPDATE `creature` SET `position_x`=4316.55, `position_y`=-5015.4, `position_z`=98.1963, `orientation`=4.5164 WHERE `guid`=11000504;

DELETE FROM `waypoint_path_node` WHERE `PathId` IN (24585500, 24585501);
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `Delay`) VALUES
(24585500, 0, 4316.55, -5015.4, 98.1963, NULL, 5482),
(24585500, 1, 4308.75, -5053.17, 98.52, NULL, 0),
(24585500, 2, 4300.12, -5078, 98.4693, NULL, 0),
(24585500, 3, 4300.33, -5094.36, 98.3913, NULL, 0),
(24585500, 4, 4296.27, -5114.47, 98.4853, NULL, 0),
(24585500, 5, 4299.5, -5130.6, 98.9295, NULL, 5017),
(24585500, 6, 4296.27, -5114.47, 98.4853, NULL, 0),
(24585500, 7, 4300.33, -5094.36, 98.3913, NULL, 0),
(24585500, 8, 4300.12, -5078, 98.4693, NULL, 0),
(24585500, 9, 4308.75, -5053.17, 98.52, NULL, 0),
(24585501, 0, 4166.99, -5071.39, 90.2181, NULL, 5261),
(24585501, 1, 4162.13, -5090.81, 93.3236, NULL, 0),
(24585501, 2, 4161.43, -5116.5, 95.8445, NULL, 0),
(24585501, 3, 4167.58, -5133.18, 97.3669, NULL, 0),
(24585501, 4, 4194.32, -5151.53, 98.3069, NULL, 5274),
(24585501, 5, 4167.58, -5133.18, 97.3669, NULL, 0),
(24585501, 6, 4161.43, -5116.5, 95.8445, NULL, 0),
(24585501, 7, 4162.13, -5090.81, 93.3008, NULL, 0);
