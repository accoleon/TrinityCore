-- Prey hunts: the zones, the targets and the amounts (PreyHuntMgr).
-- UiMapAssignment of the quest_poi UiMapIDs whose PlayerCondition is 141421 (zone 1) to 141424 (zone 4)
-- The crystal points are quest_poi_points of the second objective, per zone. The trap of a target has no source: estimate.
-- Every number is an estimate: no source gives an amount. The measured Nightmare hunt filled its crystal with at least
-- seven progress events, a world quest and one survived ambush among them, in about 4.5 minutes. A Normal hunt needs
-- fewer: five to seven of the events below.
-- The Hunt Table's offers: world state 28969 + target index holds 3 * (zone - 1) + difficulty of the target offered.

DELETE FROM `prey_hunt_zone` WHERE `Zone` IN (1, 2, 3);
INSERT INTO `prey_hunt_zone` (`Zone`, `MapID`, `AreaID`, `Comment`) VALUES
(1, 0, 15968, 'Eversong Woods'),
(2, 0, 15947, 'Zul\'Aman'),
(3, 2694, 15355, 'Harandar');

DELETE FROM `world_state` WHERE `ID` IN (28970, 28971, 28972, 28973, 28974, 28975, 28976, 28977, 28978, 28979, 28980, 28981, 28982, 28983, 28984, 28985, 28986, 28987, 28988, 28989, 28990, 28991, 28992, 28993, 28994, 28995, 28996, 28997, 28998, 28999);
INSERT INTO `world_state` (`ID`, `DefaultValue`, `Comment`) VALUES
(28970, 0, 'Prey - Hunt Table offer of target 1'),
(28971, 0, 'Prey - Hunt Table offer of target 2'),
(28972, 0, 'Prey - Hunt Table offer of target 3'),
(28973, 0, 'Prey - Hunt Table offer of target 4'),
(28974, 0, 'Prey - Hunt Table offer of target 5'),
(28975, 0, 'Prey - Hunt Table offer of target 6'),
(28976, 0, 'Prey - Hunt Table offer of target 7'),
(28977, 0, 'Prey - Hunt Table offer of target 8'),
(28978, 0, 'Prey - Hunt Table offer of target 9'),
(28979, 0, 'Prey - Hunt Table offer of target 10'),
(28980, 0, 'Prey - Hunt Table offer of target 11'),
(28981, 0, 'Prey - Hunt Table offer of target 12'),
(28982, 0, 'Prey - Hunt Table offer of target 13'),
(28983, 0, 'Prey - Hunt Table offer of target 14'),
(28984, 0, 'Prey - Hunt Table offer of target 15'),
(28985, 0, 'Prey - Hunt Table offer of target 16'),
(28986, 0, 'Prey - Hunt Table offer of target 17'),
(28987, 0, 'Prey - Hunt Table offer of target 18'),
(28988, 0, 'Prey - Hunt Table offer of target 19'),
(28989, 0, 'Prey - Hunt Table offer of target 20'),
(28990, 0, 'Prey - Hunt Table offer of target 21'),
(28991, 0, 'Prey - Hunt Table offer of target 22'),
(28992, 0, 'Prey - Hunt Table offer of target 23'),
(28993, 0, 'Prey - Hunt Table offer of target 24'),
(28994, 0, 'Prey - Hunt Table offer of target 25'),
(28995, 0, 'Prey - Hunt Table offer of target 26'),
(28996, 0, 'Prey - Hunt Table offer of target 27'),
(28997, 0, 'Prey - Hunt Table offer of target 28'),
(28998, 0, 'Prey - Hunt Table offer of target 29'),
(28999, 0, 'Prey - Hunt Table offer of target 30');
