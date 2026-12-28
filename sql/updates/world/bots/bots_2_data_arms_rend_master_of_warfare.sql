-- Arms: Rend 772, Cleave 845 (when Rend is known) and Mortal Strike 12294 (Bloodletting, below 35% health) inflict the Rend
-- bleed 388539; Master of Warfare's stack 1269394 takes its damage and critical strike damage per stack from the talent 1269306.

DELETE FROM `spell_script_names` WHERE `spell_id`=1269394;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_warr_rend_bleed' AND `spell_id` IN (772, 845, 12294);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(772, 'spell_warr_rend_bleed'),
(845, 'spell_warr_rend_bleed'),
(12294, 'spell_warr_rend_bleed'),
(1269394, 'spell_warr_master_of_warfare_stack');

-- Fueled by Violence 383103 heals for a share of the bleed damage of Rend 388539 (family mask 0x20) and Deep Wounds 262115 (0x80000): both proc it.
DELETE FROM `spell_proc` WHERE `SpellId`=383103;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(383103, 4, 524320, 262144, 1, 2, 100);
