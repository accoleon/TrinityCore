-- Killing Streak 1230916: effect 0 is tenths of a percent of Haste (1.5% per Killing Machine consumed)

DELETE FROM `spell_script_names` WHERE `spell_id`=1230916;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1230916, 'spell_dk_killing_streak_haste');
