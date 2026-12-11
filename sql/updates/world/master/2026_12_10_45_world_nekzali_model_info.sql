-- Nek'zali the Soulcoiler (259927, and 263764) display 142077: creature_model_info.
-- ESTIMATE measured from retail video, for review: no primary source has this display (no row in the newer-build DB2,
-- no sniff, no third-party core's creature_model_info). Two retail frames (https://youtu.be/S9gpwDAzYGE at 28.0 s and
-- 28.5 s, the player targeting Nek'zali at the Soulcoil Well) show her selection circle 1.375 and 1.43 times the width of
-- the swirling well (areatrigger 41698, an 8 yd sphere): a circle of about 11.2 yd. CombatReach 2.7 x DisplayScale 4.1
-- gives 11.07 yd. BoundingRadius stays the CreatureModelData CollisionWidth / 2 of model 17185, the value the core already
-- synthesizes without a row.
DELETE FROM `creature_model_info` WHERE `DisplayID` = 142077;
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `DisplayID_Other_Gender`, `VerifiedBuild`) VALUES
(142077, 0.3055556, 2.7, 0, 0);
