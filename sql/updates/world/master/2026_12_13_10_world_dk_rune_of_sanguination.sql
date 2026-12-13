-- 326801 Rune of Sanguination: procs only on a damaging hit below its health threshold, while Satiated 326809 is absent
DELETE FROM `spell_script_names` WHERE `spell_id`=326801 AND `ScriptName`='spell_dk_rune_of_sanguination';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(326801, 'spell_dk_rune_of_sanguination');
