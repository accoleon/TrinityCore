-- A Just Reward 469413 heals for its amount times the ranks of the talent 469411

DELETE FROM `spell_script_names` WHERE `spell_id`=469413;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(469413, 'spell_pal_a_just_reward_heal');
