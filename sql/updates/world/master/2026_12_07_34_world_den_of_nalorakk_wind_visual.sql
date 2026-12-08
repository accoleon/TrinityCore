-- Den of Nalorakk, Enduring Winter: the Harsh Winds wind visual. Wind Visual 1233875 has SpellXSpellVisual 470024 ->
-- SpellVisual 161413, whose only SpellVisualEvent (504133) plays kit 231116 from AreaTriggerStart to AreaTriggerEnd: the
-- visual plays on an areatrigger that names 1233875 as its SpellForVisuals, not on a cast. instance_den_of_nalorakk
-- creates this areatrigger on each player in Enduring Winter for the ten seconds of each wind.
SET @AT := 99158601;
DELETE FROM `areatrigger_template` WHERE `Id`=@AT AND `IsCustom`=1;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`ActionSetId`,`ActionSetFlags`,`VerifiedBuild`) VALUES
(@AT,1,0,0,0,0);
DELETE FROM `areatrigger_create_properties` WHERE `Id`=@AT AND `IsCustom`=1;
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(@AT,1,@AT,1,0,0,0,0,0,-1,0,0,1233875,0,0,1,1,0,0,0,0,0,0,'',0);
