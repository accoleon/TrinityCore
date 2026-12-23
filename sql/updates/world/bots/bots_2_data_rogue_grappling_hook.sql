-- Grappling Hook 195457 is a dummy at the hook's landing point: the script casts its pull 227180 there, whose jump effect names
-- jump_charge_params 541.

DELETE FROM `jump_charge_params` WHERE `id`=541;
INSERT INTO `jump_charge_params` (`id`, `speed`) VALUES
(541, 45);

DELETE FROM `spell_script_names` WHERE `spell_id`=195457 AND `ScriptName`='spell_rog_grappling_hook';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(195457, 'spell_rog_grappling_hook');
