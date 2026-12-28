-- Den of Nalorakk (map 2825): the two Thornclaw Gatherers of the western pack (Mythic Dungeon Tools group 22) stand in it: neither walks to the
-- Spirit of Hunger's Salmon Pool. In 24 Warcraft Logs runs the tank stands within 10 yd of that pool for 40 to 100 seconds and meets none
-- there. Where one is first hit on the way to the pool it was brought there: a taunt or a dispel is cast on it 3.7 to 6 seconds before the
-- first blow (Provoke 115546, Purge 370), or it follows a grip.
-- Each of the two is fought without the Earthwhisper Tenders that stand 4 to 10 yd from it, which no run of the 24 fights, and
-- without the other: 11000603 alone in nine of them. It calls no creature when it enters a fight (groupAI 0x400).
-- The two Earthwhisper Tenders between them, 11000600 and 11000601, stand 5.5 yd apart: a log's tank that strikes one of them fights
-- it without the other. Neither calls a creature.

UPDATE `creature` SET `MovementType`=0 WHERE `guid`=11000594;

UPDATE `creature_addon` SET `PathId`=0, `emote`=431 WHERE `guid`=11000594;

DELETE FROM `waypoint_path` WHERE `PathId`=24181305;

DELETE FROM `waypoint_path_node` WHERE `PathId`=24181305 AND `NodeId` IN (2, 3, 4);

DELETE FROM `creature_formations` WHERE `memberGUID` IN (11000594, 11000600, 11000601, 11000603);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(11000594, 11000594, 0, 0, 1024),
(11000600, 11000600, 0, 0, 1024),
(11000601, 11000601, 0, 0, 1024),
(11000603, 11000603, 0, 0, 1024);
