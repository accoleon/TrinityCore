-- Suramar (zone 7637) has no graveyard link, so a spirit released there goes to the faction's default graveyard on another map.
-- The links name the client's own Suramar graveyards (`world_safe_locs`) that have a Spirit Healer (6491) spawn beside them.

DELETE FROM `graveyard_zone` WHERE `GhostZone`=7637 AND `ID` IN (5495, 5496, 5497, 5498, 5584, 5589, 5590, 5591, 5592, 5593, 5594, 5595, 5597, 5598, 5599, 5601, 5602, 5603, 5604, 5606, 5609, 5650, 5676, 5758, 5855, 5858);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(5495, 7637, 'Suramar - MoonGuard Lower'),
(5496, 7637, 'Suramar - Moonguard Mid'),
(5497, 7637, 'Suramar - Moonguard Mid'),
(5498, 7637, 'Suramar - Moonguard Upper'),
(5584, 7637, 'Suramar - Moonfall Retreat'),
(5589, 7637, 'Suramar - Suramar 01'),
(5590, 7637, 'Suramar - Crumbling Coast'),
(5591, 7637, 'Suramar - Suramar 02'),
(5592, 7637, 'Suramar - Suramar 03'),
(5593, 7637, 'Suramar - Suramar 04'),
(5594, 7637, 'Suramar - Felsoul Hold E'),
(5595, 7637, 'Suramar - Felsoul Hold W'),
(5597, 7637, 'Suramar - Meredil'),
(5598, 7637, 'Suramar - Tel\'anor 01'),
(5599, 7637, 'Suramar - Tel\'anor 02'),
(5601, 7637, 'Suramar - Oculeth\'s Workshop'),
(5602, 7637, 'Suramar - Jandvik E'),
(5603, 7637, 'Suramar - Suramar 05'),
(5604, 7637, 'Suramar - Dawnscleft E'),
(5606, 7637, 'Suramar - Dawnscleft W'),
(5609, 7637, 'Suramar - Moonwhisper Gulch'),
(5650, 7637, 'Suramar - Azuregale Island'),
(5676, 7637, 'Suramar - South of Felsoul'),
(5758, 7637, 'Suramar - Crimson Forest'),
(5855, 7637, 'Suramar - Meredil'),
(5858, 7637, 'Suramar - Meredil South');
