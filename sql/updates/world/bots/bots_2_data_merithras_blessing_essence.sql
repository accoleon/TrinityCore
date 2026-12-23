-- Merithra's Blessing 1256577: only an Essence ability rolls the 20% chance (one roll per cast); casting the
-- upgraded Reversion 1256581 removes the infused buff 1256579.

DELETE FROM `spell_proc` WHERE `SpellId`=1256577;
INSERT INTO `spell_proc` (`SpellId`, `SpellTypeMask`, `SpellPhaseMask`) VALUES
(1256577, 7, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1256577, 1256581);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1256577, 'spell_evo_merithras_blessing'),
(1256581, 'spell_evo_merithras_blessing_cast');
