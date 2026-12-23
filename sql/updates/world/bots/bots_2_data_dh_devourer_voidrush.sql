-- Devourer Voidrush 1272422: Voidblade, Pierce the Veil, The Hunt and Predator's Wake cast in Void Metamorphosis grant
-- Voidrush 1272778, which reduces the form's Fury drain while it lasts.

DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dh_voidrush' AND `spell_id` IN (1245412, 1245483, 1246167, 1259431);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1245412, 'spell_dh_voidrush'),
(1245483, 'spell_dh_voidrush'),
(1246167, 'spell_dh_voidrush'),
(1259431, 'spell_dh_voidrush');
