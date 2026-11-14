-- Tirion's Devotion 392928 (Protection talent): "Lay on Hands' cooldown is reduced by 1.0 sec per Holy Power spent."
-- Spell.db2: one SPELL_AURA_DUMMY effect (EffectBasePoints 1000 ms), procs on cast successful of any ability/spell,
-- ProcCategoryRecovery 1000. With no spell_proc row and no script the aura procs on every cast and does nothing.
-- The script reduces Lay on Hands 633 by amount * Holy Power actually paid (a free spender pays 0).
DELETE FROM `spell_script_names` WHERE `spell_id`=392928 AND `ScriptName`='spell_pal_tirions_devotion';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (392928,'spell_pal_tirions_devotion');
