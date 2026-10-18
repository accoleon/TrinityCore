-- Item 613: 366636 Stasis offers quest 64864 (not auto-accept); bots accept it in the spell script
DELETE FROM `spell_script_names` WHERE `spell_id`=366636 AND `ScriptName`='spell_dracthyr_stasis_quest_start';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(366636,'spell_dracthyr_stasis_quest_start');
