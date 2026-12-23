-- Vampiric Strike (San'layn): 433901 (passive, proc roll + grant 433899), 433899 (proc buff trace), 433895 (the cast spends 433899),
-- Dark Transformation 1233448 on the pet (Gift of the San'layn 434152 -> owner buff 434153 for its duration).

DELETE FROM `spell_script_names` WHERE `spell_id` IN (433899, 433901);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((433895, 'spell_dk_vampiric_strike'), (1233448, 'spell_dk_dark_transformation_gift'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(433895, 'spell_dk_vampiric_strike'),
(433899, 'spell_dk_vampiric_strike_buff'),
(433901, 'spell_dk_vampiric_strike_passive'),
(1233448, 'spell_dk_dark_transformation_gift');
