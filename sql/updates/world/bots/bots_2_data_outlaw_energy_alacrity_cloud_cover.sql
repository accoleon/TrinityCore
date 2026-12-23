-- Outlaw Rogue: Alacrity's amount in tenths of a percent, Fatal Flourish only from off-hand swings, Pistol Shot and Main Gauche,
-- Cloud Cover's Smokescreen applying Fazed with every attack. Both procs take triggered strikes (Fan the Hammer's Pistol
-- Shots, Main Gauche, Blade Flurry's copies); the scripts hold the spell lists and the chance.

DELETE FROM `spell_proc` WHERE `SpellId` IN (35551, 441640);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `DisableEffectsMask`, `Chance`) VALUES
(35551, 276, 1, 2, 2, 0, 100),
(441640, 4372, 1, 2, 2, 2, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (35551, 193539, 441640);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(35551, 'spell_rog_fatal_flourish'),
(193539, 'spell_rog_alacrity'),
(441640, 'spell_rog_smokescreen');
