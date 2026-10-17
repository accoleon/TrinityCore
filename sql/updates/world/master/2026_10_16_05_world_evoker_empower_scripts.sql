-- Item 516: Dream Breath, Spiritbloom and Eternity Surge had no script (dummy effects only).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_evo_dream_breath','spell_evo_spiritbloom','spell_evo_eternity_surge','spell_evo_eternity_surge_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(355936,'spell_evo_dream_breath'),
(382614,'spell_evo_dream_breath'),
(367226,'spell_evo_spiritbloom'),
(382731,'spell_evo_spiritbloom'),
(359073,'spell_evo_eternity_surge'),
(382411,'spell_evo_eternity_surge'),
(359077,'spell_evo_eternity_surge_damage');
