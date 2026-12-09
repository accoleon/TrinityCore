-- Hunter: Wild Thrash's pet damage 1264355 takes the 1264359 bonus when it hits two or more enemies.
DELETE FROM `spell_script_names` WHERE `spell_id`=1264355 AND `ScriptName`='spell_hun_wild_thrash_damage';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1264355,'spell_hun_wild_thrash_damage');
