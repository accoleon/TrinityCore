-- Mountain Thane Lightning Strikes 434969: the keystone's spell script, and the melee ability damage proc flags the spell lacks.

DELETE FROM `spell_proc` WHERE `SpellId`=434969;
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(434969, 16, 1, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id`=434969;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(434969, 'spell_warr_lightning_strikes');
