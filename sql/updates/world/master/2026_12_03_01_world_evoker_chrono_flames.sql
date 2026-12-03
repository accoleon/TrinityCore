-- Chrono Flames 431443, the Chrono Flame 431442 override of Living Flame 361469, is the same dummy (TARGET_UNIT_TARGET_ANY)
-- and takes Living Flame's scripts: the damage 361500 / heal 361509 split and the Essence Burst rolls.
DELETE FROM `spell_script_names` WHERE `spell_id` = 431443 AND `ScriptName` IN ('spell_evo_living_flame',
    'spell_evo_preservation_essence_burst_living_flame', 'spell_evo_ruby_essence_burst');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(431443, 'spell_evo_living_flame'),
(431443, 'spell_evo_preservation_essence_burst_living_flame'),
(431443, 'spell_evo_ruby_essence_burst');
