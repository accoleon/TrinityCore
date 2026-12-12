-- 444779 Slayer's Malice: each specialization keeps its own effect (spell_warr_slayers_malice).
DELETE FROM `spell_script_names` WHERE `spell_id`=444779 AND `ScriptName`='spell_warr_slayers_malice';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(444779,'spell_warr_slayers_malice');
