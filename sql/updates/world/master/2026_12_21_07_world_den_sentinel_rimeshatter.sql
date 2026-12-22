-- Rimeshatter (areatrigger 40313, created by 1263585 when a Fractured Shivercore 244759 dies): a circle of 5 yd for the
-- spell's 6 s. Spell effect 179 looks its areatrigger up as (EffectMiscValue, IsCustom = 0); no DB2 AreaTrigger row exists
-- for the id, so the template row is ours.
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id`=40313;
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id`=40313;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES (40313,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(40313,0,40313,0,0,0,0,0,0,-1,0,0,1263585,0,0,5,5,0,0,0,0,0,0,'at_sentinel_rimeshatter',0);
