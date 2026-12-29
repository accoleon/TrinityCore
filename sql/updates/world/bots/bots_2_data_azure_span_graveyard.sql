-- The Azure Span (zone 13646) has no graveyard link and `world_safe_locs` holds no graveyard of the zone, so a spirit released
-- there goes to the faction's default graveyard on another map. The zone's six Spirit Healer (6491) spawns mark its graveyards;
-- each point is the healer's own position, which is an estimate of the client's point a few yards beside it.

DELETE FROM `graveyard_zone` WHERE `ID` IN (913786, 913787, 913788, 913789, 913790, 913791);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(913786, 13646, 'The Azure Span - Spirit Healer 99015436'),
(913787, 13646, 'The Azure Span - Spirit Healer 99016080'),
(913788, 13646, 'The Azure Span - Spirit Healer 99016478'),
(913789, 13646, 'The Azure Span - Spirit Healer 99030329'),
(913790, 13646, 'The Azure Span - Spirit Healer 99030383'),
(913791, 13646, 'The Azure Span - Spirit Healer 99030416');

DELETE FROM `world_safe_locs` WHERE `ID` IN (913786, 913787, 913788, 913789, 913790, 913791);
INSERT INTO `world_safe_locs` (`ID`, `MapID`, `LocX`, `LocY`, `LocZ`, `Facing`, `Comment`) VALUES
(913786, 2444, -3457.59, 3302.3, 267.043, 0, 'The Azure Span - Spirit Healer 99015436 - GY'),
(913787, 2444, -2685.07, 3357.84, 441.207, 0, 'The Azure Span - Spirit Healer 99016080 - GY'),
(913788, 2444, -4997.92, 894.108, 618.37, 0, 'The Azure Span - Spirit Healer 99016478 - GY'),
(913789, 2444, -3566.48, 1014.91, 623.199, 0, 'The Azure Span - Spirit Healer 99030329 - GY'),
(913790, 2444, -3582.27, 1690.01, 519.865, 0, 'The Azure Span - Spirit Healer 99030383 - GY'),
(913791, 2444, -3626.56, 3667.19, 208.782, 0, 'The Azure Span - Spirit Healer 99030416 - GY');
