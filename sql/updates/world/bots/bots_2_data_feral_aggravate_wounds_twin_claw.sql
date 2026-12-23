-- Feral: Aggravate Wounds 441829 extends the caster's Dreadful Wounds on each cast of an attack with an Energy cost; Twin Claw
-- 1271635 follows a single target melee ability with Twin Claw 1271636 at its effect 0 chance; Predator 449864 sets its combo
-- point generator damage bonus from the druid's haste each second; Rip, Rake, Thrash and Dreadful Wound keep the Tiger's Fury
-- periodic bonus they were applied under; Berserk's periodic combo point 343216 and Primal Fury 16953 store the points past the
-- cap in Overflowing Power 405189.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (16953, 343216, 405233, 441829, 449864, 1271635);
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dru_tigers_fury_bleed_snapshot' AND `spell_id` IN (1079, 155722, 441812);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1079, 'spell_dru_tigers_fury_bleed_snapshot'),
(16953, 'spell_dru_overflowing_power_store'),
(155722, 'spell_dru_tigers_fury_bleed_snapshot'),
(343216, 'spell_dru_overflowing_power_store'),
(405233, 'spell_dru_tigers_fury_bleed_snapshot'),
(441812, 'spell_dru_tigers_fury_bleed_snapshot'),
(441829, 'spell_dru_aggravate_wounds'),
(449864, 'spell_dru_predator_haste_damage'),
(1271635, 'spell_dru_twin_claw');
