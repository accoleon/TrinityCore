-- The Twin Fangs (3421): Vile Flood 1294293's areatrigger 42841 (an aura on Vexhul for the 14 s channel) is a beam 12 yd wide
-- and 75 yd long from Vexhul: retail raid finder victims of 1294605 stand within 5.7 yd of the turning beam's line (90 %) at
-- 22-73 yd from Vexhul.
DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `AreaTriggerCreatePropertiesId`=42841 AND `IsCustom`=0;
INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`,`IsCustom`,`Idx`,`VerticeX`,`VerticeY`,`VerticeTargetX`,`VerticeTargetY`,`VerifiedBuild`) VALUES
(42841,0,0,0,-6,NULL,NULL,0),
(42841,0,1,75,-6,NULL,NULL,0),
(42841,0,2,75,6,NULL,NULL,0),
(42841,0,3,0,6,NULL,NULL,0);

-- Vile Flood 1294293 is cast at Surge (265238), which stands 10 yd from Vexhul in the venom hole; Vexhul has no line of sight
-- to it there through the 4 s cast, so the cast failed at its end (no aura, no areatrigger, no damage). Retail raid finder:
-- the cast lands on Surge every time.
DELETE FROM `disables` WHERE `sourceType`=0 AND `entry`=1294293;
INSERT INTO `disables` (`sourceType`,`entry`,`flags`,`params_0`,`params_1`,`comment`) VALUES
(0,1294293,64,'','','Ignore LOS for Vile Flood (Vexhul at Surge in the venom hole)');
