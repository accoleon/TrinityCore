-- Exhilarating Execution 428486: every damaging melee or magic ability of the rogue is offered to the script, which takes the finishing moves.

DELETE FROM `spell_proc` WHERE `SpellId`=428486;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(428486, 8, 69648, 1, 2, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id`=428486;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(428486, 'spell_rog_exhilarating_execution');
