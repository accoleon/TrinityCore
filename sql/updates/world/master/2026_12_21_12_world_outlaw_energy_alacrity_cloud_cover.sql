-- Outlaw Rogue: Alacrity's amount in tenths of a percent, Fatal Flourish only from off-hand swings, Pistol Shot and Main Gauche,
-- Cloud Cover's Smokescreen applying Fazed with every attack. Both procs take triggered strikes (Fan the Hammer's Pistol
-- Shots, Main Gauche, Blade Flurry's copies); the scripts hold the spell lists and the chance.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (193539,35551,441640) AND `ScriptName` IN ('spell_rog_alacrity','spell_rog_fatal_flourish','spell_rog_smokescreen');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(193539,'spell_rog_alacrity'),
(35551,'spell_rog_fatal_flourish'),
(441640,'spell_rog_smokescreen');

DELETE FROM `spell_proc` WHERE `SpellId` IN (35551,441640);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(35551,0,0,0,0,0,0,0x114,0,1,2,0,0x2,0,0,100,0,0),
(441640,0,0,0,0,0,0,0x1114,0,1,2,0,0x2,0x2,0,100,0,0);
