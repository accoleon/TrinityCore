-- item 1153: a death on map 2858 (Quel'Danas Scenario, zone 16182) found no graveyard and repopped off the map; link one at the Light's Summons landing.
DELETE FROM `world_safe_locs` WHERE `ID` = 91153;
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(91153, 2858, 11124.66, -4509.65, 79.46, 0.7435, 'Isle of Quel''Danas (Midnight intro) - Light''s Summons landing (item 1153)');
DELETE FROM `graveyard_zone` WHERE `ID` = 91153;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(91153, 16182, 'Isle of Quel''Danas (Midnight intro) - Light''s Summons landing (item 1153)');
