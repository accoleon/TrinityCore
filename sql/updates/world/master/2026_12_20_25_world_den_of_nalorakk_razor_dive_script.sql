-- Den of Nalorakk (map 2825): Keen-Eyed Striker 241816/245752 Razor Dive 1238440 skips players bleeding from Razor Dive and keeps its previous victim at the retail rate (spell_den_of_nalorakk_razor_dive)
DELETE FROM `spell_script_names` WHERE `spell_id` = 1238440 AND `ScriptName` = 'spell_den_of_nalorakk_razor_dive';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1238440, 'spell_den_of_nalorakk_razor_dive');
