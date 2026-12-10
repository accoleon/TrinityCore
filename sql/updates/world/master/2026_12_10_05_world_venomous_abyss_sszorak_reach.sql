-- Sszorak (DungeonEncounter 3420): his display (142788, display scale 1.75) has no creature_model_info, so his combat
-- reach was the default 1.5 x 1.75 = 2.6 yd and a player's melee range to him 5.5 yd. Retail raid finder kills (Warcraft
-- Logs) land the players' melee swings on him from 3.8 to 11.5 yd (the 10th to the 90th percentile, median 8.0): a combat
-- reach of 5.0 at the display scale (8.75 yd) gives a melee range of 11.6 yd to a player. The bounding radius is the
-- median of the sniffed models whose combat reach is 5.0.
DELETE FROM `creature_model_info` WHERE `DisplayID`=142788;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `DisplayID_Other_Gender`, `VerifiedBuild`) VALUES
(142788, 2.5, 5.0, 0, 0); -- Sszorak
