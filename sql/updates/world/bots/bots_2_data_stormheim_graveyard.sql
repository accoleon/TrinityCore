-- Stormheim (zone 7541) has no graveyard link, so a spirit released there goes to the faction's default graveyard on another map.
-- The links name the client's own Stormheim graveyards (`world_safe_locs`) that have a Spirit Healer (6491) spawn beside them.
-- The points of the Alliance's and the Horde's own camps (5017, 5185, 5186) are left out: a link holds for both factions.

DELETE FROM `graveyard_zone` WHERE `GhostZone`=7541 AND `ID` IN (4998, 5018, 5019, 5020, 5028, 5038, 5041, 5073, 5079, 5094, 5116, 5184, 5187, 5189, 5430, 5431, 5618, 5620, 5709, 5768);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(4998, 7541, 'Stormheim - Aggramar\'s Vault'),
(5018, 7541, 'Stormheim - Thorignir Roost'),
(5019, 7541, 'Stormheim - Stormwing Rookery'),
(5020, 7541, 'Stormheim - Hreidshallr'),
(5028, 7541, 'Stormheim - MawofNashal'),
(5038, 7541, 'Stormheim - Weeping Bluffs'),
(5041, 7541, 'Stormheim - Valdisdall'),
(5073, 7541, 'Stormheim - Stony Highlands'),
(5079, 7541, 'Stormheim - Kvaldir Bay'),
(5094, 7541, 'Stormheim - Skold Ashil'),
(5116, 7541, 'Stormheim - Ravenbear'),
(5184, 7541, 'Stormheim - Mystics'),
(5187, 7541, 'Stormheim - Bronzeleaf Thicket'),
(5189, 7541, 'Stormheim - Brewery'),
(5430, 7541, 'Stormheim - GalebrokenPath-2'),
(5431, 7541, 'Stormheim - GalebrokenPath-1'),
(5618, 7541, 'Stormheim - Storm\'s Reach North'),
(5620, 7541, 'Stormheim - Storm\'s Reach South'),
(5709, 7541, 'Stormheim - Watchman\'s Rock'),
(5768, 7541, 'Stormheim - Blackhawk\'s Bulwark');
