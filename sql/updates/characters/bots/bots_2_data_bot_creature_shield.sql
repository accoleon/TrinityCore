-- The shields creatures put on themselves whose spell gives no amount (a script sets it), as a share of the creature's maximum
-- health. The server raises a share when it sees more, so a row that is there stays.

-- Rumbling Ward of a Terra Rumbler.
INSERT IGNORE INTO `bot_creature_shield` (`spell`, `health_share`) VALUES (1296518, 0.2);
