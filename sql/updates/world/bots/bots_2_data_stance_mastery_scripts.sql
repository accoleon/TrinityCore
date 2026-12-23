-- Battle Stance and Berserker Stance: the effect Stance Mastery 1280961 adds has no amount without the talent

DELETE FROM `spell_script_names` WHERE `spell_id` IN (386164, 386196, 1280961);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(386164, 'spell_warr_battle_stance'),
(386196, 'spell_warr_berserker_stance'),
(1280961, 'spell_warr_stance_mastery');
