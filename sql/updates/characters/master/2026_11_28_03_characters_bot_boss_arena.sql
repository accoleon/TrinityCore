-- bot_boss_arena: the floor a boss encounter is fought on, by boss creature entry (BotHazard LoadCreatureRows). In a
-- boss encounter whose boss has a row, every spot a party bot picks - the ranged / healer stand (BotAI::UpdateStandSpot),
-- a carried area's drop (UpdateCarriedAreaAvoidance), a hazard escape and a charge block - stays within `radius` of the
-- centre, inside the other bounds (casting reach of the victim, healer range, line of sight). centre_x/y/z NULL: the
-- boss's home position (where it is pulled from).
CREATE TABLE IF NOT EXISTS `bot_boss_arena` (
  `entry` int unsigned NOT NULL,
  `radius` float NOT NULL,
  `centre_x` float DEFAULT NULL,
  `centre_y` float DEFAULT NULL,
  `centre_z` float DEFAULT NULL,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Den of Nalorakk, Nalorakk 246404. Measured on data/mmaps map 2825 (docs/evidence/i1266-run2/arena-extent.py): a
-- flood fill of the navmesh polygons from Nalorakk's spawn (5015.96, -4846.00, -23.41) on the arena floor (polygon
-- centres within 3 yd of its height, 70 yd of the spawn) covers x 4949.3..5029.1, y -4883.7..-4814.9; the largest
-- disc of that floor (a 1 yd grid) is centred (4996, -4849) with radius 30 yd. The row keeps 2 yd inside it (28 yd):
-- Nalorakk's spawn is 20.2 yd from the centre, Zul'jarra 246409 (4957.34, -4844.57) 38.9 yd, outside it.
DELETE FROM `bot_boss_arena` WHERE `entry` = 246404;
INSERT INTO `bot_boss_arena` (`entry`,`radius`,`centre_x`,`centre_y`,`centre_z`,`comment`) VALUES
(246404,28,4996,-4849,-23.41,'Nalorakk arena: largest navmesh floor disc (30 yd at 4996,-4849, data/mmaps 2825) less 2 yd');
