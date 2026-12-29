-- Highmountain (zone 7503) has no graveyard link, so a spirit released there goes to the faction's default graveyard on another map.
-- The links name the client's own Highmountain graveyards (`world_safe_locs`) that have a Spirit Healer (6491) spawn beside them.

DELETE FROM `graveyard_zone` WHERE `GhostZone`=7503 AND `ID` IN (5109, 5201, 5202, 5203, 5204, 5205, 5206, 5207, 5208, 5209, 5216, 5217, 5435, 5460, 5551, 5552, 5764, 5767);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(5109, 7503, 'Highmountain - Mesa'),
(5201, 7503, 'Highmountain - Riverbend - Rivermane'),
(5202, 7503, 'Highmountain - Bloodhunt Highland'),
(5203, 7503, 'Highmountain - Shipwreck Cove'),
(5204, 7503, 'Highmountain - Feltotem Coast'),
(5205, 7503, 'Highmountain - Thundertotem'),
(5206, 7503, 'Highmountain - Skyhorn'),
(5207, 7503, 'Highmountain - Nesingwary\'s Retreat'),
(5208, 7503, 'Highmountain - Prepfoot Compound'),
(5209, 7503, 'Highmountain - Rockaway Coast - Murloc Vinette'),
(5216, 7503, 'Highmountain - LonehoofWatch'),
(5217, 7503, 'Highmountain - FrosthoofWatch'),
(5435, 7503, 'Highmountain - Thundertotem Cave'),
(5460, 7503, 'Highmountain - Trueshot Lodge'),
(5551, 7503, 'Highmountain - Skyhorn - Northern'),
(5552, 7503, 'Highmountain - Path of Huln'),
(5764, 7503, 'Highmountain - The Ettinwalk'),
(5767, 7503, 'Highmountain - Sunfrost Glade');
