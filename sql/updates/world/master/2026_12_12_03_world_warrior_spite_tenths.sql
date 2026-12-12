-- 383852 Spite: its damage and critical strike damage modifiers carry tenths of a percent (spell_warr_spite).
DELETE FROM `spell_script_names` WHERE `spell_id`=383852 AND `ScriptName`='spell_warr_spite';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(383852,'spell_warr_spite');
