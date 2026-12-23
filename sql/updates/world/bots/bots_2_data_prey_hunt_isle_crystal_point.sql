-- The first of the two Hard crystal points on the Coiled Isle: 5996.94, -10943.7 is under a rock top that no path leaves.
-- This one, 19 yards north, is on the ground around it. It is an estimate like the point it replaces.

DELETE FROM `prey_hunt_target` WHERE `Zone`=5 AND `QuestID` IN (91210, 91214, 91218, 91222, 91226, 91230, 91234, 91238, 91242, 91244, 91246, 91248, 91250, 91252, 91254);
INSERT INTO `prey_hunt_target` (`QuestID`, `Zone`, `Difficulty`, `TargetIndex`, `CrystalX`, `CrystalY`, `CrystalZ`, `CrystalEntry`, `TargetEntry`, `AmbusherEntry`, `TrapEntry`, `Comment`) VALUES
(91210, 5, 2, 1, 6000, -10925, 173.88, 249029, 246438, 247334, 247042, 'Magister Sunbreaker (Hard), The Coiled Isle'),
(91214, 5, 2, 3, 6000, -10925, 173.88, 249029, 246927, 247336, 247053, 'Senior Tinker Ozwold (Hard), The Coiled Isle'),
(91218, 5, 2, 5, 6000, -10925, 173.88, 249029, 246932, 247338, 247070, 'Mordril Shadowfell (Hard), The Coiled Isle'),
(91222, 5, 2, 7, 6000, -10925, 173.88, 249029, 246936, 247340, 247071, 'Phaseblade Talasha (Hard), The Coiled Isle'),
(91226, 5, 2, 9, 6000, -10925, 173.88, 249029, 246940, 247342, 247072, 'Jo\'zolo the Breaker (Hard), The Coiled Isle'),
(91230, 5, 2, 11, 6000, -10925, 173.88, 249029, 246944, 247344, 247073, 'The Talon of Jan\'alai (Hard), The Coiled Isle'),
(91234, 5, 2, 13, 6000, -10925, 173.88, 249029, 246948, 247346, 247074, 'Ranger Swiftglade (Hard), The Coiled Isle'),
(91238, 5, 2, 15, 6000, -10925, 173.88, 249029, 246952, 247348, 247075, 'Petyoll the Razorleaf (Hard), The Coiled Isle'),
(91242, 5, 2, 17, 6000, -10925, 173.88, 249029, 246956, 247350, 247076, 'High Vindicator Vureem (Hard), The Coiled Isle'),
(91244, 5, 2, 19, 6000, -10925, 173.88, 249029, 246960, 247352, 247078, 'Praetor Singularis (Hard), The Coiled Isle'),
(91246, 5, 2, 21, 6000, -10925, 173.88, 249029, 246965, 247354, 247080, 'Executor Kaenius (Hard), The Coiled Isle'),
(91248, 5, 2, 23, 6000, -10925, 173.88, 249029, 246972, 247356, 247079, 'Knight-Errant Bloodshatter (Hard), The Coiled Isle'),
(91250, 5, 2, 25, 6000, -10925, 173.88, 249029, 246976, 247358, 247077, 'Lost Theldrin (Hard), The Coiled Isle'),
(91252, 5, 2, 27, 6000, -10925, 173.88, 249029, 246980, 247360, 247081, 'Thornspeaker Edgath (Hard), The Coiled Isle'),
(91254, 5, 2, 29, 6000, -10925, 173.88, 249029, 246985, 247362, 247082, 'Grothoz, the Burning Shadow (Hard), The Coiled Isle');
