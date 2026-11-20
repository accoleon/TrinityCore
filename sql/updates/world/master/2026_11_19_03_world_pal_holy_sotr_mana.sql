-- Holy Paladin Shield of the Righteous 415091 returns mana through 1270617 (item 1129).
DELETE FROM `spell_script_names` WHERE `spell_id` = 415091 AND `ScriptName` = 'spell_pal_holy_shield_of_the_righteous';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(415091, 'spell_pal_holy_shield_of_the_righteous');
