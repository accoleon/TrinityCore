-- Azsuna (zone 7334) has no graveyard link, so a spirit released there goes to the faction's default graveyard on another map.
-- The links name the client's own Azsuna graveyards (`world_safe_locs`) that have a Spirit Healer (6491) spawn beside them.
-- The underwater point of the Timeworn Strand (5652) is left out.

DELETE FROM `graveyard_zone` WHERE `GhostZone`=7334 AND `ID` IN (4949, 4950, 4951, 4952, 4953, 4954, 4983, 4984, 4985, 5010, 5011, 5012, 5013, 5014, 5015, 5610, 5612, 5613, 5621, 5675, 5745, 5780, 5856);
INSERT INTO `graveyard_zone` (`ID`, `GhostZone`, `Comment`) VALUES
(4949, 7334, 'Azsuna - Azurewing Repose'),
(4950, 7334, 'Azsuna - Crumbled Palace'),
(4951, 7334, 'Azsuna - Ruins of Nar\'thalas'),
(4952, 7334, 'Azsuna - Shipwreck Arena'),
(4953, 7334, 'Azsuna - Oceanus Cove'),
(4954, 7334, 'Azsuna - Illidari Stand'),
(4983, 7334, 'Azsuna - Rhut\'van Passage'),
(4984, 7334, 'Azsuna - The Lost Orchard'),
(4985, 7334, 'Azsuna - Vanquish Point'),
(5010, 7334, 'Azsuna - Mak\'rana'),
(5011, 7334, 'Azsuna - El\'dranil Lagoon'),
(5012, 7334, 'Azsuna - Hatecoil Warcamp'),
(5013, 7334, 'Azsuna - Farondale'),
(5014, 7334, 'Azsuna - Llothien Woods'),
(5015, 7334, 'Azsuna - Timeworn Strand North'),
(5610, 7334, 'Azsuna - Isle of the Watchers East'),
(5612, 7334, 'Azsuna - Isle of the Watchers North'),
(5613, 7334, 'Azsuna - Isle of the Watchers Central'),
(5621, 7334, 'Azsuna - Illidari Perch'),
(5675, 7334, 'Azsuna - Rhut\'van Divide'),
(5745, 7334, 'Azsuna - El\'dranil Peak'),
(5780, 7334, 'Azsuna - Seabreak Isle'),
(5856, 7334, 'Azsuna - Temple of a Thousand Lights');
