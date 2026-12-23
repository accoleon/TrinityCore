-- Campaign npcs of Silvermoon City that stood on the terrain below the city's floors.
-- Silvermoon City had no graveyard: the dead of the city went to the default one of their faction, a continent away.

DELETE FROM `creature` WHERE `guid` IN (99401607, 99401608, 99482328, 99482329, 99482330);
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `VerifiedBuild`) VALUES
(99401607, 235386, 0, 8459.59, -4603.84, 48.26, 0, 300, 69497),
(99401608, 235405, 0, 8547.52, -4323.22, 21.75, 0, 300, 69497),
(99482328, 237511, 1, 8549.39, -4620.12, 33.2, 1.23861, 300, 0),
(99482329, 237511, 1, 8545.65, -4620.12, 33.2, 1.23861, 300, 0),
(99482330, 237565, 1, 8541.91, -4620.12, 33.2, 1.23861, 300, 0);

DELETE FROM `graveyard_zone` WHERE `GhostZone`=15969 AND `ID` IN (100109, 100119);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(100109, 15969, 'Silvermoon City - Sunstrider Isle'),
(100119, 15969, 'Silvermoon City - Dawnstar Spire');
