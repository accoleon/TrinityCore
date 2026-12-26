-- Eternal Sanctity 1215245 is a spell-label duration modifier on Apotheosis (effect 0, aura 219); it carries no dummy proc
-- for spell_pri_eternal_sanctity to handle, and the script is removed.
-- Preemptive Care 440671: effect 0's flat Renew duration applies to Discipline only (spell_pri_preemptive_care).

DELETE FROM `spell_script_names` WHERE `spell_id`=440671;
DELETE FROM `spell_script_names` WHERE `spell_id`=1215245 AND `ScriptName`='spell_pri_eternal_sanctity';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(440671, 'spell_pri_preemptive_care');

-- Burning Vehemence 372307: the client data names no proc flags, so the row names them: the direct damage (not the ticks) of
-- Holy Fire 14914. Its damage 400370 strikes the enemies near the target and leaves the target out.
DELETE FROM `spell_proc` WHERE `SpellId`=372307;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(372307, 6, 1048576, 0x10000, 1, 2, 100);
DELETE FROM `spell_script_names` WHERE `spell_id`=400370;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(400370, 'spell_pri_burning_vehemence_damage');
