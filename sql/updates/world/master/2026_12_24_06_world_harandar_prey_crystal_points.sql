-- Prey hunts: three crystal points of Harandar stand where quest_poi_points puts them. The place 12 yd under 91121's is a piece
-- of ground no walk reaches; the other two points are reached by flight.
UPDATE `prey_hunt_target` SET `CrystalZ`=1227 WHERE `QuestID`=91121 AND `Zone`=3;
UPDATE `prey_hunt_target` SET `CrystalX`=62, `CrystalY`=-789, `CrystalZ`=1049 WHERE `QuestID`=91109 AND `Zone`=3;
UPDATE `prey_hunt_target` SET `CrystalX`=246, `CrystalY`=743, `CrystalZ`=1245 WHERE `QuestID`=91111 AND `Zone`=3;
