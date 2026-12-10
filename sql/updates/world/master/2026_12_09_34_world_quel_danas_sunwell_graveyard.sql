-- A death at the Sunwell entrance of the Quel'Danas scenario (zone 16182) revives beside Lady Liadrin, not at the far graveyard above the Void ramp.
DELETE FROM `world_safe_locs` WHERE `ID` = 91688;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(91688, 2858, 10906.0, -4620.6, 37.67, 6.2, 'Isle of Quel''Danas (Midnight intro) - Sunwell entrance beside Lady Liadrin');
DELETE FROM `graveyard_zone` WHERE `ID` = 91688;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(91688, 16182, 'Isle of Quel''Danas (Midnight intro) - Sunwell entrance beside Lady Liadrin');
