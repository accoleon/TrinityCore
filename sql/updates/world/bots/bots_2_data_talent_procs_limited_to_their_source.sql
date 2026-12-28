-- Procs whose client data matches every ability or swing, limited to the spell or event their tooltip names.
-- Druid: Ursine Vigor 377842 (shifting into Bear Form 5487), Strike for the Heart 441845 (Mangle 33917, Guardian: script),
-- Heart of the Wild 1261867 outside a form (an empowered Wild Growth 48438), Fluid Form 449193's
-- change of form by Shred, Rake, Skull Bash and Mangle,
-- Savage Fury 449645 (Tiger's Fury 5217), Apex Predator's Craving 391881 (Rip's damage; the script rolls the chance).
-- Rogue: Loaded Dice 256170 (Adrenaline Rush 13750, a melee-class spell: it procs as a melee ability 0x10) and its buff
-- 256171, whose one charge is for the next Roll the Bones 1214909, Thousand Cuts 441346 (auto-attacks, the client data's procs per minute),
-- Recuperator's heal on Slice and Dice 315496.
-- Warrior: Honed Reflexes 391271 (a successful interrupt), Wild Strikes 382946 (critical auto-attacks), Pain and Gain 382549
-- (any damage taken: the family of the striking spell does not matter).

DELETE FROM `spell_proc` WHERE `SpellId` IN (256170, 256171, 377842, 382946, 391271, 391881, 441346, 441845, 449645);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`) VALUES
(256170, 8, 0, 128, 0, 0, 1040, 0, 0, 2, 0, 100),
(256171, 8, 0, 0, 0, 131072, 1024, 0, 0, 2, 0, 100),
(377842, 7, 1073741824, 0, 0, 2, 0, 4, 0, 0, 0, 100),
(382946, 0, 0, 0, 0, 0, 4, 0, 0, 0, 2, 100),
(391271, 4, 0, 0, 0, 0, 332048, 0, 0, 2, 4096, 100),
(391881, 7, 0, 0, 2097152, 0, 262144, 0, 1, 2, 0, 100),
(441346, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 100),
(441845, 7, 0, 64, 0, 0, 16, 0, 1, 2, 0, 100),
(449645, 7, 0, 0, 2048, 0, 1024, 0, 0, 2, 0, 100);
UPDATE `spell_proc` SET `SpellFamilyName`=0 WHERE `SpellId`=382549;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (377842, 391881, 441346, 1261867);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1822, 'spell_dru_fluid_form'), (5221, 'spell_dru_fluid_form'), (33917, 'spell_dru_fluid_form'), (106839, 'spell_dru_fluid_form'), (315496, 'spell_rog_slice_and_dice_recuperator'), (441845, 'spell_dru_strike_for_the_heart'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1822, 'spell_dru_fluid_form'),
(5221, 'spell_dru_fluid_form'),
(33917, 'spell_dru_fluid_form'),
(106839, 'spell_dru_fluid_form'),
(315496, 'spell_rog_slice_and_dice_recuperator'),
(377842, 'spell_dru_ursine_vigor'),
(391881, 'spell_dru_apex_predators_craving'),
(441346, 'spell_rog_thousand_cuts'),
(441845, 'spell_dru_strike_for_the_heart'),
(1261867, 'spell_dru_heart_of_the_wild');
