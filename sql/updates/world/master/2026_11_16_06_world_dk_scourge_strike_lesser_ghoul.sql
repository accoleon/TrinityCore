-- Scourge Strike 55090 / Clawing Shadows 207311 / Vampiric Strike 433895 (Lesser Ghoul 1254252 effect 1) consume a Lesser Ghoul 1254252 stack and summon Lesser Ghoul 275430;
-- Raise Dead marker 1242866 is dropped once the ghoul is gone (it is Raise Dead 46584's ExcludeCasterAuraSpell)
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_scourge_strike_lesser_ghoul','spell_dk_raise_dead_marker');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(55090,'spell_dk_scourge_strike_lesser_ghoul'),
(207311,'spell_dk_scourge_strike_lesser_ghoul'),
(433895,'spell_dk_scourge_strike_lesser_ghoul'),
(1242866,'spell_dk_raise_dead_marker');
