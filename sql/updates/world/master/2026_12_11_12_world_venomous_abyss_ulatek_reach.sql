-- Ula'tek (DungeonEncounter 3492): Ula'tek's (display 140369) and Gore Rattle's (display 141466, scale 0.6) combat reach.
-- Retail raid finder kills (Warcraft Logs) put the players' melee swings at 15 to 25 yd from Ula'tek and 12 to 15.6 yd
-- from Gore Rattle (the 10th to the 90th percentile): a combat reach of 22.0 gives a melee range of 24.8 yd to a player,
-- and 21.0 (12.6 yd at the display scale) gives 15.4 yd. Without a row both displays fell back to the default reach and
-- a 5 yd melee range. The bounding radius is not measured.
DELETE FROM `creature_model_info` WHERE `DisplayID` IN (140369, 141466);
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `DisplayID_Other_Gender`, `VerifiedBuild`) VALUES
(140369, 5.0, 22.0, 0, 0), -- Ula'tek
(141466, 5.0, 21.0, 0, 0); -- Gore Rattle
