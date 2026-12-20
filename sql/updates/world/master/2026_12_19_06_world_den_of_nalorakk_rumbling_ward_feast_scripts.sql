-- Den of Nalorakk: Rumbling Ward 1296518 (Terra Rumbler) shield amount, Feast of Misery 1238687 (Spirit of Hunger) script
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1296518, 1238687) AND `ScriptName` IN ('spell_den_of_nalorakk_rumbling_ward', 'spell_den_of_nalorakk_feast_of_misery');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296518, 'spell_den_of_nalorakk_rumbling_ward'),
(1238687, 'spell_den_of_nalorakk_feast_of_misery');
