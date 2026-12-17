-- The Twin Fangs (3421): Vile Flood 1294293's areatrigger 42841 (an aura on Vexhul for the 14 s channel) is a beam 12 yd wide
-- and 75 yd long from Vexhul: retail raid finder victims of 1294605 stand within 5.7 yd of the turning beam's line (90 %) at
-- 22-73 yd from Vexhul.
DELETE FROM `areatrigger_create_properties_polygon_vertex` WHERE `AreaTriggerCreatePropertiesId`=42841 AND `IsCustom`=0;
INSERT INTO `areatrigger_create_properties_polygon_vertex` (`AreaTriggerCreatePropertiesId`,`IsCustom`,`Idx`,`VerticeX`,`VerticeY`,`VerticeTargetX`,`VerticeTargetY`,`VerifiedBuild`) VALUES
(42841,0,0,0,-6,NULL,NULL,0),
(42841,0,1,75,-6,NULL,NULL,0),
(42841,0,2,75,6,NULL,NULL,0),
(42841,0,3,0,6,NULL,NULL,0);
