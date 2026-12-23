-- Hammer of Wrath (1241288): wings apply/remove the Judgment -> Hammer of Wrath 24275 override 1241410; 24275 logs its cast

DELETE FROM `spell_script_names` WHERE `spell_id` IN (454373, 1241410);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((24275, 'spell_pal_hammer_of_wrath'), (31884, 'spell_pal_hammer_of_wrath_wings'), (231895, 'spell_pal_hammer_of_wrath_wings'), (454351, 'spell_pal_hammer_of_wrath_wings'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(24275, 'spell_pal_hammer_of_wrath'),
(31884, 'spell_pal_hammer_of_wrath_wings'),
(231895, 'spell_pal_hammer_of_wrath_wings'),
(454351, 'spell_pal_hammer_of_wrath_wings'),
(454373, 'spell_pal_hammer_of_wrath_wings'),
(1241410, 'spell_pal_hammer_of_wrath_override');
