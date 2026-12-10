-- The Coiled Altar (DungeonEncounter 3429): Zul'jan's (display 142472, scale 1.2) and Hex Lord Malacrass's (display
-- 142140) combat reach. Retail raid finder kills (Warcraft Logs) put the players' melee swings at 2.5 to 8.0 yd from
-- Zul'jan and 1.8 to 6.1 yd from Malacrass (the 10th to the 90th percentile): a combat reach of 4.0 (4.8 yd at the
-- display scale) gives a melee range of 7.6 yd to a player, and 3.0 gives 5.8 yd. Without a row both displays fell back
-- to the default reach and a 5 yd melee range. The bounding radius is not measured.
DELETE FROM `creature_model_info` WHERE `DisplayID` IN (142472, 142140);
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `DisplayID_Other_Gender`, `VerifiedBuild`) VALUES
(142472, 1.0, 4.0, 0, 0), -- Zul'jan
(142140, 0.75, 3.0, 0, 0); -- Hex Lord Malacrass
