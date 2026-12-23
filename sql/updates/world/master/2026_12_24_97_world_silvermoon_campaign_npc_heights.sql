-- Campaign npcs of Silvermoon City that stood on the terrain below the city's floors.
UPDATE `creature` SET `position_y` = -4620.12, `position_z` = 33.20 WHERE `guid` IN (99482328, 99482329, 99482330) AND `id` IN (237511, 237565);
UPDATE `creature` SET `position_z` = 48.26 WHERE `guid` = 99401607 AND `id` = 235386;
UPDATE `creature` SET `position_z` = 21.75 WHERE `id` = 235405 AND `map` = 0 AND `position_z` < 0;

-- Silvermoon City had no graveyard: the dead of the city went to the default one of their faction, a continent away.
DELETE FROM `graveyard_zone` WHERE `ID` IN (100109, 100119) AND `GhostZone` = 15969;
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(100109, 15969, 'Silvermoon City - Sunstrider Isle'),
(100119, 15969, 'Silvermoon City - Dawnstar Spire');
