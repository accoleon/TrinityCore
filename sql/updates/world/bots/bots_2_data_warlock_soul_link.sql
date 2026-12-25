-- Soul Link 108415: its stamina (effect 2) is given only while Grimoire of Sacrifice 196099 is active

DELETE FROM `spell_script_names` WHERE `spell_id` IN (108415, 196099);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(108415, 'spell_warl_soul_link'),
(196099, 'spell_warl_grimoire_of_sacrifice_soul_link');
