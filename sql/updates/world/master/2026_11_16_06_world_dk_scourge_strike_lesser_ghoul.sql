-- Scourge Strike 55090 / Clawing Shadows 207311 consume a Lesser Ghoul 1254252 stack and summon Lesser Ghoul 275430
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_dk_scourge_strike_lesser_ghoul';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(55090,'spell_dk_scourge_strike_lesser_ghoul'),
(207311,'spell_dk_scourge_strike_lesser_ghoul');
