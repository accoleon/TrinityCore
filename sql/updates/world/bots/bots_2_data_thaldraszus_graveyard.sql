-- Thaldraszus (zone 13647) has no graveyard link and `world_safe_locs` holds no graveyard of the zone, so a spirit released
-- there goes to the faction's default graveyard on another map. The zone's Spirit Healer (6491) spawns mark its graveyards;
-- each point is the healer's own position, which is an estimate of the client's point a few yards beside it.

DELETE FROM `graveyard_zone` WHERE `ID` IN (913792, 913793, 913794, 913795);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(913792, 13647, 'Thaldraszus - Spirit Healer 99018082'),
(913793, 13647, 'Thaldraszus - Spirit Healer 99018508'),
(913794, 13647, 'Thaldraszus - Spirit Healer 99018657'),
(913795, 13647, 'Thaldraszus - Spirit Healer 99018987');

DELETE FROM `world_safe_locs` WHERE `ID` IN (913792, 913793, 913794, 913795);
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(913792, 2444, -1217.55, -405.177, 1013.61, 0, 'Thaldraszus - Spirit Healer 99018082 - GY'),
(913793, 2444, -124.059, -1793.86, 730.5, 0, 'Thaldraszus - Spirit Healer 99018508 - GY'),
(913794, 2444, -895.846, -2376.36, 1117.62, 0, 'Thaldraszus - Spirit Healer 99018657 - GY'),
(913795, 2444, 281.957, -2772.16, 1413.99, 0, 'Thaldraszus - Spirit Healer 99018987 - GY');
