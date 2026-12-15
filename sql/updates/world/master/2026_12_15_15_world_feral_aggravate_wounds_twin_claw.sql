-- Feral: Aggravate Wounds 441829 extends the caster's Dreadful Wounds on each cast of an attack with an Energy cost; Twin Claw
-- 1271635 follows a single target melee ability with Twin Claw 1271636 at its effect 0 chance; Predator 449864 sets its combo
-- point generator damage bonus from the druid's haste each second.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_aggravate_wounds','spell_dru_twin_claw','spell_dru_predator_haste_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(441829,'spell_dru_aggravate_wounds'),
(1271635,'spell_dru_twin_claw'),
(449864,'spell_dru_predator_haste_damage');
