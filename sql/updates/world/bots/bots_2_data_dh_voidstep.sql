-- Devourer Voidstep: Vengeful Retreat spends Voidstep's temporary charge, ends Voidstep and releases its explosion
-- (spell_dh_voidstep_vengeful_retreat); the explosion is no longer a proc of Voidstep's aura.

DELETE FROM `spell_proc` WHERE `SpellId`=1223157;

DELETE FROM `spell_script_names` WHERE `spell_id`=198793 AND `ScriptName`='spell_dh_voidstep_vengeful_retreat';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(198793, 'spell_dh_voidstep_vengeful_retreat');
