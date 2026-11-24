-- Hammer of Wrath (1241288): wings apply/remove the Judgment -> Hammer of Wrath 24275 override 1241410; 24275 logs its cast
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_hammer_of_wrath_wings','spell_pal_hammer_of_wrath','spell_pal_hammer_of_wrath_override');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(31884,'spell_pal_hammer_of_wrath_wings'),
(231895,'spell_pal_hammer_of_wrath_wings'),
(454351,'spell_pal_hammer_of_wrath_wings'),
(454373,'spell_pal_hammer_of_wrath_wings'),
(24275,'spell_pal_hammer_of_wrath'),
(1241410,'spell_pal_hammer_of_wrath_override');
