-- Den of Nalorakk (map 2825): one of the two Thornclaw Gatherers of the western pack (Mythic Dungeon Tools group 22) walks from its pack
-- to the Spirit of Hunger's Salmon Pool. Its first hits in five Warcraft Logs runs (+5, +21, three at +24), seconds from the fight's start:
-- (4147,-5083) and (4144,-5092) at 144, (4153.9,-5093.1) at 130, (4140,-5117) at 148, (4137.5,-5119.4) at 124, (4131.6,-5117.9) at 133;
-- the other Gatherer stands at (4139.3,-5081.6) in the same runs. No run has one at (4145.5,-5071.8).

UPDATE `creature` SET `MovementType`=2 WHERE `guid`=11000594;

UPDATE `creature_addon` SET `PathId`=24181305, `emote`=0 WHERE `guid`=11000594;

DELETE FROM `waypoint_path` WHERE `PathId`=24181305;
INSERT INTO `waypoint_path` (`PathId`, `Flags`, `Comment`) VALUES
(24181305, 1, 'Thornclaw Gatherer - Patrol');

DELETE FROM `waypoint_path_node` WHERE `PathId`=24181305 AND `NodeId` IN (2, 3, 4);
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`) VALUES
(24181305, 2, 4150, -5093, 95.2),
(24181305, 3, 4144, -5108, 96.9),
(24181305, 4, 4139, -5117.5, 97.9);
