-- Prey hunts: three crystal points of Harandar stand where quest_poi_points puts them. The place 12 yd under 91121's is a piece
-- of ground no walk reaches; the other two points are reached by flight.

DELETE FROM `prey_hunt_target` WHERE `Zone`=3 AND `QuestID` IN (91109, 91111, 91121);
INSERT INTO `prey_hunt_target` (`QuestID`, `Zone`, `Difficulty`, `TargetIndex`, `CrystalX`, `CrystalY`, `CrystalZ`, `CrystalEntry`, `TargetEntry`, `AmbusherEntry`, `TrapEntry`, `Comment`) VALUES
(91109, 3, 1, 15, 62, -789, 1049, 249029, 246505, 247348, 247075, 'Petyoll the Razorleaf (Normal), Harandar'),
(91111, 3, 1, 17, 246, 743, 1245, 249029, 246507, 247350, 247076, 'High Vindicator Vureem (Normal), Harandar'),
(91121, 3, 1, 27, -718, 404, 1227, 249029, 246518, 247360, 247081, 'Thornspeaker Edgath (Normal), Harandar');
