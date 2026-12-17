-- The Twin Fangs (DungeonEncounter 3421): the ring of a Submerge impact (boss_twin_fangs ShowSlickRings), custom areatrigger
-- 44108: no action, the impact's 6 yd (Submerge 1308556 effect 0 radius), drawn with Submerge's visual from 2.5 s after the
-- submerge until the venom lands and areatrigger 44108 forms the Noxious Slick there.
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=1 AND `Id`=44108;
DELETE FROM `areatrigger_template` WHERE `IsCustom`=1 AND `Id`=44108;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`ActionSetId`,`ActionSetFlags`,`VerifiedBuild`) VALUES
(44108,1,0,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`MaxSummons`,`MaxUnits`,`PositionalSoundKitId`,`TimeToTargetScale`,`Speed`,`SpeedIsTime`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`Roll`,`Pitch`,`Yaw`,`TargetRoll`,`TargetPitch`,`TargetYaw`,`ScriptName`,`VerifiedBuild`) VALUES
(44108,1,44108,1,0,0,0,0,0,-1,0,0,1308556,NULL,NULL,0,0,1,0,0,6,6,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'',0);
