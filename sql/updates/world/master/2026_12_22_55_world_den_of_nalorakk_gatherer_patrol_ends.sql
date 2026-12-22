-- Den of Nalorakk (map 2825): the patrolling Thornclaw Gatherer turns at (4147,-5083), its northernmost first hit in the Warcraft Logs
-- runs, not inside the pack it stood in. Three of the six first hits are at the Salmon Pool end, (4140,-5117) to (4131.6,-5117.9): it
-- stands there for about half of its round (two walks of about 14 seconds).
SET @PATH := 24181305;
UPDATE `waypoint_path_node` SET `PositionX`=4147,`PositionY`=-5083,`PositionZ`=95,`Delay`=0 WHERE `PathId`=@PATH AND `NodeId`=0;
UPDATE `waypoint_path_node` SET `PositionX`=4148.5,`PositionY`=-5088,`PositionZ`=95.1,`Delay`=0 WHERE `PathId`=@PATH AND `NodeId`=1;
UPDATE `waypoint_path_node` SET `Delay`=28000 WHERE `PathId`=@PATH AND `NodeId`=5;
