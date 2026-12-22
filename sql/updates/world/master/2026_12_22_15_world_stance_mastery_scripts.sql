-- Battle Stance and Berserker Stance: the effect Stance Mastery 1280961 adds has no amount without the talent
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_stance_mastery', 'spell_warr_battle_stance', 'spell_warr_berserker_stance');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1280961, 'spell_warr_stance_mastery'),
(386164, 'spell_warr_battle_stance'),
(386196, 'spell_warr_berserker_stance');
