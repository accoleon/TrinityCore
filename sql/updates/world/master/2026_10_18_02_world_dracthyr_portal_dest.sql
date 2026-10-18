-- Item 613: Non-Evoker Dracthyr starter (map 2785) "Portal to Stormwind/Orgrimmar"
-- spellcaster objects 462394/467029 cast 461393/464441, whose effect 0 is
-- TELEPORT_UNITS to TARGET_DEST_DB with no spell_target_position row - the
-- teleport had no destination. Chromie's spots (Stormwind / Orgrimmar).
DELETE FROM `spell_target_position` WHERE `ID` IN (461393, 464441);
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(461393, 0, 0, 0, -8196.3, 745.3, 78.4, 4.4611, 0),
(464441, 0, 0, 1, 1557.15, -4216.37, 54.1, 3.4479, 0);
