-- Eternal Sanctity 1215245 is a spell-label duration modifier on Apotheosis (effect 0, aura 219); it carries no dummy proc
-- for spell_pri_eternal_sanctity to handle, and the script is removed.
DELETE FROM `spell_script_names` WHERE `spell_id` = 1215245 AND `ScriptName` = 'spell_pri_eternal_sanctity';
-- Preemptive Care 440671: effect 0's flat Renew duration applies to Discipline only (spell_pri_preemptive_care).
DELETE FROM `spell_script_names` WHERE `spell_id` = 440671 AND `ScriptName` = 'spell_pri_preemptive_care';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (440671, 'spell_pri_preemptive_care');
