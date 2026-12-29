-- Val'sharah (zone 7558) has no graveyard link, so a spirit released there goes to the faction's default graveyard on another map.
-- The links name the client's own Val'sharah graveyards (`world_safe_locs`) that have a Spirit Healer (6491) spawn beside them.

DELETE FROM `graveyard_zone` WHERE `GhostZone`=7558 AND `ID` IN (5045, 5064, 5065, 5066, 5067, 5068, 5069, 5071, 5110, 5647, 5763);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(5045, 7558, 'Val\'sharah - Bradensbrook'),
(5064, 7558, 'Val\'sharah - Field of Dreamers'),
(5065, 7558, 'Val\'sharah - Starsong Refuge'),
(5066, 7558, 'Val\'sharah - Temple of Elune'),
(5067, 7558, 'Val\'sharah - Shala\'nir'),
(5068, 7558, 'Val\'sharah - Andu\'talah'),
(5069, 7558, 'Val\'sharah - Tangled Cleft'),
(5071, 7558, 'Val\'sharah - Lunarwing Shallows'),
(5110, 7558, 'Val\'sharah - Heroes\' Rest'),
(5647, 7558, 'Val\'sharah - Grizzleweald'),
(5763, 7558, 'Val\'sharah - Starstalker\'s Point');
