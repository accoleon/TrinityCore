-- Procs whose client data matches every ability or swing, limited to the spell or event their tooltip names.
-- Druid: Ursine Vigor 377842 (shifting into Bear Form 5487), Strike for the Heart 441845 (Mangle 33917, Guardian: script),
--   Heart of the Wild 1261867 outside a form (an empowered Wild Growth 48438), Fluid Form 449193's
--   change of form by Shred, Rake, Skull Bash and Mangle,
--   Savage Fury 449645 (Tiger's Fury 5217), Apex Predator's Craving 391881 (Rip's damage; the script rolls the chance).
-- Rogue: Loaded Dice 256170 (Adrenaline Rush 13750, a melee-class spell: it procs as a melee ability 0x10), Thousand Cuts 441346 (auto-attacks, the client data's procs per minute),
--   Recuperator's heal on Slice and Dice 315496.
-- Warrior: Honed Reflexes 391271 (a successful interrupt), Wild Strikes 382946 (critical auto-attacks), Pain and Gain 382549
--   (any damage taken: the family of the striking spell does not matter).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_strike_for_the_heart','spell_dru_heart_of_the_wild','spell_dru_fluid_form','spell_dru_ursine_vigor','spell_dru_apex_predators_craving','spell_rog_slice_and_dice_recuperator','spell_rog_thousand_cuts');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(441845,'spell_dru_strike_for_the_heart'),
(1261867,'spell_dru_heart_of_the_wild'),
(5221,'spell_dru_fluid_form'),
(1822,'spell_dru_fluid_form'),
(106839,'spell_dru_fluid_form'),
(33917,'spell_dru_fluid_form'),
(377842,'spell_dru_ursine_vigor'),
(391881,'spell_dru_apex_predators_craving'),
(315496,'spell_rog_slice_and_dice_recuperator'),
(441346,'spell_rog_thousand_cuts');

DELETE FROM `spell_proc` WHERE `SpellId` IN (377842,441845,449645,391881,256170,441346,391271,382946,382549);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(377842,0,7,0x40000000,0x0,0x0,0x2,0x0,0x4,0x0,0x0,0x0,0x0,0x0,0,100,0,0),
(441845,0,7,0x0,0x40,0x0,0x0,0x10,0x0,0x1,0x2,0x0,0x0,0x0,0,100,0,0),
(449645,0,7,0x0,0x0,0x800,0x0,0x400,0x0,0x0,0x2,0x0,0x0,0x0,0,100,0,0),
(391881,0,7,0x0,0x0,0x200000,0x0,0x40000,0x0,0x1,0x2,0x0,0x0,0x0,0,100,0,0),
(256170,0,8,0x0,0x80,0x0,0x0,0x410,0x0,0x0,0x2,0x0,0x0,0x0,0,100,0,0),
(441346,0,0,0x0,0x0,0x0,0x0,0x4,0x0,0x0,0x0,0x0,0x0,0x0,0,100,0,0),
(391271,0,4,0x0,0x0,0x0,0x0,0x51110,0x0,0x0,0x2,0x1000,0x0,0x0,0,100,0,0),
(382946,0,0,0x0,0x0,0x0,0x0,0x4,0x0,0x0,0x0,0x2,0x0,0x0,0,100,0,0),
(382549,0,0,0x0,0x0,0x0,0x0,0x0,0x0,0x1,0x0,0x0,0x0,0x0,0,0,0,0);
