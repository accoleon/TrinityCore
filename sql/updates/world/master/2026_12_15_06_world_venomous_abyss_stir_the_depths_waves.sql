-- The Twin Fangs (DungeonEncounter 3421): Stir the Depths' waves of venom, areatrigger 42316 (created by 1289521, SPELL_EFFECT_CREATE_AREATRIGGER
-- 179, EffectMiscValue 42316). No sniff: a sphere of 4 yd, the venom mound the raid finder video shows rolling across the platform. A player
-- inside takes 1292807 (damage every second, removed on leaving); at_venomous_abyss_ground adds one Eternal Venom stack per entry and
-- removes the wave when the encounter stops. The boss script moves each wave (InitSplines) from the venom hole outward.
DELETE FROM `areatrigger_template_actions` WHERE `IsCustom`=0 AND `AreaTriggerId`=42316;
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id`=42316;
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id`=42316;
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`ActionSetId`,`ActionSetFlags`,`VerifiedBuild`) VALUES
(42316,0,0,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`MaxSummons`,`MaxUnits`,`PositionalSoundKitId`,`TimeToTargetScale`,`Speed`,`SpeedIsTime`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`Roll`,`Pitch`,`Yaw`,`TargetRoll`,`TargetPitch`,`TargetYaw`,`ScriptName`,`VerifiedBuild`) VALUES
(42316,0,42316,0,0,0,0,0,0,-1,0,0,NULL,NULL,NULL,0,0,5.5,0,0,4,4,0,0,0,0,0,0,0,0,0,NULL,NULL,NULL,'at_venomous_abyss_ground',0);
INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES
(42316,0,0,1292807,2);
