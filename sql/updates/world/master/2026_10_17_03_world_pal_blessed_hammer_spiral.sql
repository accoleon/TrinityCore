-- item 636 run 2: Blessed Hammer (204019 -> 6006) is a hammer SPIRALLING OUT from the cast point, ~3 loops in 5 s to ~16 yd,
-- not the run-1 orbit (Speed 1 yd/s on a 10 yd circle = 62.8 s per loop, so it barely moved).
-- Path: Archimedean spiral r = 16 * theta / (6*pi), theta 0..6*pi, 12 points per loop, clockwise from above,
-- offsets relative to the AT and rotated by the caster's facing (AreaTrigger::InitSplineOffsets).
-- SpeedIsTime=1 Speed=5: the whole path takes 5 s (= SpellDuration 28).
-- The spline is walked at constant speed along its length, so the radius grows ~sqrt(t) (about 7 yd at 1 s, 10 at 2 s,
-- 14 at 4 s, 16 at 5 s). No MoveCurveId: client Curve 61077 (~t^2) is evaluated by the core as a Catmull-Rom that stalls
-- below x=0.335 and freezes after x=0.676 (docs/evidence/paladin636/NOTES.md, run 2).
-- Sphere radius 3 (was 2). Every pass re-enters a target and hits it again (areatrigger_pal_blessed_hammer).
DELETE FROM `areatrigger_create_properties_orbit` WHERE `AreaTriggerCreatePropertiesId` = 6006 AND `IsCustom` = 0;
DELETE FROM `areatrigger_create_properties_spline_point` WHERE `AreaTriggerCreatePropertiesId` = 6006 AND `IsCustom` = 0;
UPDATE `areatrigger_create_properties` SET `Speed` = 5, `SpeedIsTime` = 1, `MoveCurveId` = 0, `ShapeData0` = 3, `ShapeData1` = 3 WHERE `Id` = 6006 AND `IsCustom` = 0;

INSERT INTO `areatrigger_create_properties_spline_point` (`AreaTriggerCreatePropertiesId`, `IsCustom`, `Idx`, `X`, `Y`, `Z`, `VerifiedBuild`) VALUES
(6006, 0, 0, 0.000, -0.000, 0, 0),
(6006, 0, 1, 0.385, -0.222, 0, 0),
(6006, 0, 2, 0.444, -0.770, 0, 0),
(6006, 0, 3, 0.000, -1.333, 0, 0),
(6006, 0, 4, -0.889, -1.540, 0, 0),
(6006, 0, 5, -1.925, -1.111, 0, 0),
(6006, 0, 6, -2.667, -0.000, 0, 0),
(6006, 0, 7, -2.694, 1.556, 0, 0),
(6006, 0, 8, -1.778, 3.079, 0, 0),
(6006, 0, 9, -0.000, 4.000, 0, 0),
(6006, 0, 10, 2.222, 3.849, 0, 0),
(6006, 0, 11, 4.234, 2.444, 0, 0),
(6006, 0, 12, 5.333, 0.000, 0, 0),
(6006, 0, 13, 5.004, -2.889, 0, 0),
(6006, 0, 14, 3.111, -5.389, 0, 0),
(6006, 0, 15, 0.000, -6.667, 0, 0),
(6006, 0, 16, -3.556, -6.158, 0, 0),
(6006, 0, 17, -6.543, -3.778, 0, 0),
(6006, 0, 18, -8.000, -0.000, 0, 0),
(6006, 0, 19, -7.313, 4.222, 0, 0),
(6006, 0, 20, -4.444, 7.698, 0, 0),
(6006, 0, 21, -0.000, 9.333, 0, 0),
(6006, 0, 22, 4.889, 8.468, 0, 0),
(6006, 0, 23, 8.853, 5.111, 0, 0),
(6006, 0, 24, 10.667, 0.000, 0, 0),
(6006, 0, 25, 9.623, -5.556, 0, 0),
(6006, 0, 26, 5.778, -10.007, 0, 0),
(6006, 0, 27, 0.000, -12.000, 0, 0),
(6006, 0, 28, -6.222, -10.777, 0, 0),
(6006, 0, 29, -11.162, -6.444, 0, 0),
(6006, 0, 30, -13.333, -0.000, 0, 0),
(6006, 0, 31, -11.932, 6.889, 0, 0),
(6006, 0, 32, -7.111, 12.317, 0, 0),
(6006, 0, 33, 0.000, 14.667, 0, 0),
(6006, 0, 34, 7.556, 13.087, 0, 0),
(6006, 0, 35, 13.472, 7.778, 0, 0),
(6006, 0, 36, 16.000, 0.000, 0, 0);
