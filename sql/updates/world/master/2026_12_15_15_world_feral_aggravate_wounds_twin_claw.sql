-- Feral: Aggravate Wounds 441829 extends the caster's Dreadful Wounds on each cast of an attack with an Energy cost; Twin Claw
-- 1271635 follows a single target melee ability with Twin Claw 1271636 at its effect 0 chance.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_aggravate_wounds','spell_dru_twin_claw');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(441829,'spell_dru_aggravate_wounds'),
(1271635,'spell_dru_twin_claw');
