-- Den of Nalorakk (map 2825): the Thornclaw Gatherer of the western pack has no patrol (see the gatherer patrol file): the ends of its
-- path are gone with it.

DELETE FROM `waypoint_path_node` WHERE `PathId`=24181305 AND `NodeId` IN (0, 1, 5);
