-- Arms: Rend 772, Cleave 845 (when Rend is known) and Mortal Strike 12294 (Bloodletting, below 35% health) inflict the Rend
-- bleed 388539; Master of Warfare's stack 1269394 takes its damage and critical strike damage per stack from the talent 1269306.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_rend_bleed', 'spell_warr_master_of_warfare_stack');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(772, 'spell_warr_rend_bleed'),
(845, 'spell_warr_rend_bleed'),
(12294, 'spell_warr_rend_bleed'),
(1269394, 'spell_warr_master_of_warfare_stack');
