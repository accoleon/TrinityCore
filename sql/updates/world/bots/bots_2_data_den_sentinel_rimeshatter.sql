-- Rimeshatter (areatrigger 40313, created by 1263585 when a Fractured Shivercore 244759 dies): a circle of 5 yd for the
-- spell's 6 s. Spell effect 179 looks its areatrigger up as (EffectMiscValue, IsCustom = 0); no DB2 AreaTrigger row exists
-- for the id, so the template row is ours.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=40313;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `SpellForVisuals`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(40313, 0, 40313, 0, 1263585, 5, 5, 'at_sentinel_rimeshatter');

DELETE FROM `areatrigger_template` WHERE `Id`=40313;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(40313, 0);
