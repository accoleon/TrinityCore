-- Vampiric Speed 434028: the casts of Death's Advance 48265 and Wraith Walk 212552 (the family mask of its effect 0) give 434029 to up to four nearby allies.

DELETE FROM `spell_proc` WHERE `SpellId`=434028;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask1`, `SpellFamilyMask3`, `ProcFlags2`, `SpellPhaseMask`, `DisableEffectsMask`, `Chance`, `Cooldown`) VALUES
(434028, 15, 1, 134217728, 4, 1, 1, 100, 100);

DELETE FROM `spell_script_names` WHERE `spell_id`=434029;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(434029, 'spell_dk_vampiric_speed');
