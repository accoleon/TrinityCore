-- An enemy killed in the zone of an active hunt can leave a Minor Coalescing Anguish (257203); the creature it calls gives
-- the hunt's progress. The chance is percent per kill, an estimate; 0 leaves the zone's kills without one.

DELETE FROM `prey_hunt_zone` WHERE `Zone`=5;
INSERT INTO `prey_hunt_zone` (`Zone`, `MapID`, `AreaID`, `KillAnguishChance`, `Comment`) VALUES
(5, 0, 16365, 15, 'The Coiled Isle');
