-- Den of Nalorakk, Enduring Winter: the Harsh Winds wind visual. Wind Visual 1233875 has SpellXSpellVisual 470024 ->
-- SpellVisual 161413, whose only SpellVisualEvent (504133) plays kit 231116 from AreaTriggerStart to AreaTriggerEnd: the
-- visual plays on an areatrigger that names 1233875 as its SpellForVisuals, not on a cast. instance_den_of_nalorakk
-- creates this areatrigger on each player in Enduring Winter for the ten seconds of each wind.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99158601;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `SpellForVisuals`, `ShapeData0`, `ShapeData1`) VALUES
(99158601, 1, 99158601, 1, 1233875, 1, 1);

DELETE FROM `areatrigger_template` WHERE `Id`=99158601;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99158601, 1);
