-- Mole machine shadowforge.

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=144181;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(144181, 281586, 1);

DELETE FROM `spell_target_position` WHERE `ID`=281586;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(281586, 0, 0, 2081, 1703.5, 453.1, 201.7, 2.33, 40593);
