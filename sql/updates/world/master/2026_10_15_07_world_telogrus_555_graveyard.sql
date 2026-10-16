-- item 555 bug 7: releasing spirit inside Telogrus Rift (map 1622) sent the player to Westfall; link a graveyard at the 553 entry point.
DELETE FROM `world_safe_locs` WHERE `ID` = 90555;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(90555, 1622, 1381.51, 2873.42, 57.80, 0, 'Telogrus Rift Scenario - entry (item 555)');
DELETE FROM `graveyard_zone` WHERE `ID` = 90555;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(90555, 9188, 'Telogrus Rift - entry graveyard (item 555)');
