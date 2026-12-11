-- Twist of Fate (390972), Piety (1246802) and its heal (443126)
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pri_twist_of_fate_talent','spell_pri_piety','spell_pri_piety_heal');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(390972,'spell_pri_twist_of_fate_talent'),
(1246802,'spell_pri_piety'),
(443126,'spell_pri_piety_heal');
