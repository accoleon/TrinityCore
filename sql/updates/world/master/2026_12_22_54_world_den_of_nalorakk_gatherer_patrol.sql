-- Den of Nalorakk (map 2825): one of the two Thornclaw Gatherers of the western pack (Mythic Dungeon Tools group 22) walks from its pack
-- to the Spirit of Hunger's Salmon Pool. Its first hits in five Warcraft Logs runs (+5, +21, three at +24), seconds from the fight's start:
-- (4147,-5083) and (4144,-5092) at 144, (4153.9,-5093.1) at 130, (4140,-5117) at 148, (4137.5,-5119.4) at 124, (4131.6,-5117.9) at 133;
-- the other Gatherer stands at (4139.3,-5081.6) in the same runs. No run has one at (4145.5,-5071.8).
SET @GUID := 11000594;
SET @PATH := 24181305;
UPDATE `creature` SET `MovementType`=2, `wander_distance`=0 WHERE `guid`=@GUID AND `id`=241813;
UPDATE `creature_addon` SET `PathId`=@PATH, `emote`=0 WHERE `guid`=@GUID;
DELETE FROM `waypoint_path` WHERE `PathId`=@PATH;
INSERT INTO `waypoint_path` (`PathId`,`MoveType`,`Flags`,`Velocity`,`Comment`) VALUES
(@PATH,0,1,NULL,'Thornclaw Gatherer - Patrol');
DELETE FROM `waypoint_path_node` WHERE `PathId`=@PATH;
INSERT INTO `waypoint_path_node` (`PathId`,`NodeId`,`PositionX`,`PositionY`,`PositionZ`,`Orientation`,`Delay`) VALUES
(@PATH,0,4145.51,-5071.83,94.67,NULL,4000),
(@PATH,1,4147,-5083,95,NULL,0),
(@PATH,2,4150,-5093,95.2,NULL,0),
(@PATH,3,4144,-5108,96.9,NULL,0),
(@PATH,4,4139,-5117.5,97.9,NULL,0),
(@PATH,5,4131.6,-5117.9,99.8,NULL,4000);
