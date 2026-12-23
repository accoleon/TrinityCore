-- Den of Nalorakk (map 2825): the patrolling Thornclaw Gatherer turns at (4147,-5083), its northernmost first hit in the Warcraft Logs
-- runs, not inside the pack it stood in. Three of the six first hits are at the Salmon Pool end, (4140,-5117) to (4131.6,-5117.9): it
-- stands there for about half of its round (two walks of about 14 seconds).

DELETE FROM `waypoint_path_node` WHERE `PathId`=24181305 AND `NodeId` IN (0, 1, 5);
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Delay`) VALUES
(24181305, 0, 4147, -5083, 95, 0),
(24181305, 1, 4148.5, -5088, 95.1, 0),
(24181305, 5, 4131.6, -5117.9, 99.8, 28000);
