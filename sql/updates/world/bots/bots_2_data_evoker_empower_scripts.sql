-- Dream Breath, Spiritbloom and Eternity Surge had no script (dummy effects only).

DELETE FROM `spell_script_names` WHERE `spell_id` IN (355936, 359073, 359077, 367226, 382411, 382614, 382731);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(355936, 'spell_evo_dream_breath'),
(359073, 'spell_evo_eternity_surge'),
(359077, 'spell_evo_eternity_surge_damage'),
(367226, 'spell_evo_spiritbloom'),
(382411, 'spell_evo_eternity_surge'),
(382614, 'spell_evo_dream_breath'),
(382731, 'spell_evo_spiritbloom');
