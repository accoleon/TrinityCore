-- The Twin Fangs (DungeonEncounter 3421): Vexhul and Ithraz fight from fixed points in the venom off the east edge of
-- the Pit of Fangs platform, 32 yd apart, and their melee reaches the platform. Retail raid finder kills (Warcraft Logs)
-- place Vexhul at (691.6, -16.2) and Ithraz at (691.3, 15.9) for the whole fight, and the players' melee swings land on
-- them from 13 to 31 yd (the 10th to the 90th percentile): a combat reach of 17.5 at the display scale 1.6 (28 yd)
-- gives a melee range of 30.8 yd to a player.
UPDATE `creature` SET `position_x`=691.6, `position_y`=-16.2, `orientation`=2.594 WHERE `guid`=99401951 AND `id`=257361;
UPDATE `creature` SET `position_x`=691.3, `position_y`=15.9, `orientation`=3.686 WHERE `guid`=99401952 AND `id`=257368;

DELETE FROM `creature_model_info` WHERE `DisplayID` IN (140993, 141309);
INSERT INTO `creature_model_info` (`DisplayID`, `BoundingRadius`, `CombatReach`, `DisplayID_Other_Gender`, `VerifiedBuild`) VALUES
(140993, 10.17, 17.5, 0, 0), -- Vexhul
(141309, 10.17, 17.5, 0, 0); -- Ithraz
