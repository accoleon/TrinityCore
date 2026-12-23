-- Scourge Strike 55090 / Clawing Shadows 207311 / Vampiric Strike 433895 (Lesser Ghoul 1254252 effect 1) consume a Lesser Ghoul 1254252 stack and summon Lesser Ghoul 275430;
-- Raise Dead marker 1242866 is dropped once the ghoul is gone (it is Raise Dead 46584's ExcludeCasterAuraSpell)

DELETE FROM `spell_script_names` WHERE `spell_id`=1242866;
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dk_scourge_strike_lesser_ghoul' AND `spell_id` IN (55090, 207311, 433895);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(55090, 'spell_dk_scourge_strike_lesser_ghoul'),
(207311, 'spell_dk_scourge_strike_lesser_ghoul'),
(433895, 'spell_dk_scourge_strike_lesser_ghoul'),
(1242866, 'spell_dk_raise_dead_marker');
