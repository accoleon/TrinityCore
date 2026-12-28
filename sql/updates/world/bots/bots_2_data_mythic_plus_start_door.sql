-- The wall that closes a Mythic+ dungeon's start area during the countdown (MythicPlusMgr::GetStartDoor)
-- Den of Nalorakk: "Challenge Mode - Start Door v2 (Line 6.0)", the golden wall with the arcs of the retail videos.
-- X: the logged players of seven retail keys stop at x 4459.88 or 4459.97 before the timer starts, whatever their y (-4910.9 to
-- -4917.6): a collision radius of 0.389 or 0.306 before a face at x 4460.27; the door's collision box is 0.6594 * 6 deep on that side.
-- Orientation: the wall faces the start area along -x; the order of the arcs in the videos is that of the model seen from its front.
-- Size: the passage is 71 yards wide there (navmesh y -4950 to -4879); the box of the 6.0 door is 84, of the 3.0 door 42.
-- The arcs of a retail frame beside those of our client fit a scale of 6.1 to 6.3.
-- Estimated: y, from the largest arc's place in the videos (within about 2 yards); z, the floor height at the wall.
-- A dungeon without a row has no wall: its place is not known.

DELETE FROM `mythic_plus_start_door`;
INSERT INTO `mythic_plus_start_door` (`MapChallengeModeID`, `GameObjectID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(586, 463946, 4464.23, -4918.9, 14.1, 3.14159); -- Den of Nalorakk
