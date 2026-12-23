-- releasing spirit inside Telogrus Rift (map 1622) sent the player to Westfall; link a graveyard at the 553 entry point.

DELETE FROM `graveyard_zone` WHERE `ID`=90555;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(90555, 9188, 'Telogrus Rift - entry graveyard (item 555)');
