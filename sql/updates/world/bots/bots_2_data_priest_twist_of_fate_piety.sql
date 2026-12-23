-- Twist of Fate (390972), Piety (1246802) and its heal (443126)

DELETE FROM `spell_script_names` WHERE `spell_id` IN (390972, 443126, 1246802);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(390972, 'spell_pri_twist_of_fate_talent'),
(443126, 'spell_pri_piety_heal'),
(1246802, 'spell_pri_piety');
