-- Mass Disintegrate 436335 (the Disintegrate cast under 436336) and the Bombardments 434300 mark 434473.
-- The mark procs on a damaging hit by any attacker (DB2 flags and 30% chance), at most once per 2 s: retail raid finder
-- Devastation logs on Ula'tek show 26-99 Bombardment hits in a 315-484 s fight, 2-3 per Mass Disintegrate mark.

DELETE FROM `spell_proc` WHERE `SpellId`=434473;
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`, `Cooldown`) VALUES
(434473, 1, 2, 2000);

DELETE FROM `spell_script_names` WHERE `spell_id`=434473;
DELETE FROM `spell_script_names` WHERE `spell_id`=356995 AND `ScriptName`='spell_evo_mass_disintegrate';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(356995, 'spell_evo_mass_disintegrate'),
(434473, 'spell_evo_bombardments_mark');
