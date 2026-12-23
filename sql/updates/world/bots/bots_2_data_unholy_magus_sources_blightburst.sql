-- Unholy Death Knight: Magus of the Dead from Dark Transformation and Army of the Dead, Forbidden Knowledge's Dread Plague ghouls,
-- Blightburst on Putrefy, Reaping on Dark Transformation, Soul Reaper's Lesser Ghouls.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (390220, 1240996, 1277016);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((42650, 'spell_dk_army_of_the_dead_magus'), (343294, 'spell_dk_soul_reaper_lesser_ghoul'), (1233448, 'spell_dk_dark_transformation_magus'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(42650, 'spell_dk_army_of_the_dead_magus'),
(343294, 'spell_dk_soul_reaper_lesser_ghoul'),
(390220, 'spell_dk_putrefy_blightburst'),
(1233448, 'spell_dk_dark_transformation_magus'),
(1240996, 'spell_dk_dread_plague_forbidden_knowledge'),
(1277016, 'spell_dk_putrefy_blightburst');
