-- Recuperate (1231411) campfire: leaving it clears the caster's lockout aura

DELETE FROM `areatrigger_create_properties` WHERE `Id`=38187;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `TimeToTargetScale`, `Speed`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(38187, 0, 39879, 0, 30000, 0, 2, 2, 'at_gen_recuperate', 61967);
