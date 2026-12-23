-- Word of Glory: Rank 2 (315921) self-heal bonus + mana refund

DELETE FROM `spell_script_names` WHERE `spell_id`=85673 AND `ScriptName`='spell_pal_word_of_glory';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(85673, 'spell_pal_word_of_glory');
