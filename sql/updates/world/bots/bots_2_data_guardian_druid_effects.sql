-- Guardian Druid: talents, hero talents, class set and the Rage of melee attacks taken that had no script.
-- 1178: a melee attack taken counts when an absorb or a block takes all of it, once per 750 ms.
-- 1278886: damage taken that is not periodic, absorbed or not; the rate is DB2's 3 a minute.
-- 377210: Thrash 77758, its bleed 192090 and Maul.
-- 393414: the Rage a cast spends. 425217: damage done. 1269617: Mangle, Maul, Raze, Ravage.

DELETE FROM `spell_proc` WHERE `SpellId` IN (1178, 393414, 425217, 1269617, 1278886);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`, `Cooldown`) VALUES
(1178, 0, 0, 0, 40, 1, 2, 9283, 100, 750),
(393414, 0, 0, 0, 0, 7, 1, 0, 100, 0),
(425217, 0, 0, 0, 0, 1, 2, 0, 0, 0),
(1269617, 7, 2048, 64, 16, 1, 2, 0, 100, 0),
(1278886, 0, 0, 0, 0, 1, 2, 9283, 0, 0);
UPDATE `spell_proc` SET `SpellFamilyMask1`=256 WHERE `SpellId`=377210;
-- 210706 Gore: "Thrash, Swipe, Moonfire, and Maul have a chance to reset the cooldown on Mangle": each creature a strike hits rolls the DB2
-- chance (SpellPhaseMask 2; SimulationCraft's trigger_gore_t::impact), once per 200 ms at most (DB2 ProcCategoryRecovery). Moonfire's damage is 164812
-- (family mask 0x40000), which 8921 triggers, and Flashing Claws' Thrash is triggered as well (AttributesMask 2). A tick is no strike (DB2 ProcFlags).
DELETE FROM `spell_proc` WHERE `SpellId`=210706;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`) VALUES
(210706, 7, 264192, 1048576, 134217728, 1, 2, 1027, 2);
-- 1301286 Gorestained Claws: the Mangle it raised spends it, as Gore 93622.
DELETE FROM `spell_proc` WHERE `SpellId`=1301286;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `Charges`) VALUES
(1301286, 7, 0, 64, 16, 1, 2, 1027, 8, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1178, 8936, 102558, 192081, 197626, 203962, 204066, 372505, 393414, 425217, 1251407, 1269617, 1269658, 1278800, 1292031, 1301157, 1310213);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((5487, 'spell_dru_persistence'), (5487, 'spell_dru_talent_effects'), (22842, 'spell_dru_frenzied_regeneration_guardian'), (50334, 'spell_dru_berserk_extension'), (50334, 'spell_dru_talent_effects'), (77758, 'spell_dru_thrash_guardian_procs'), (164812, 'spell_dru_talent_effects'), (192090, 'spell_dru_thrash_bear_bleed'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1178, 'spell_dru_bear_form_melee_rage'),
(5487, 'spell_dru_persistence'),
(5487, 'spell_dru_talent_effects'),
(22842, 'spell_dru_frenzied_regeneration_guardian'),
(50334, 'spell_dru_berserk_extension'),
(50334, 'spell_dru_talent_effects'),
(77758, 'spell_dru_thrash_guardian_procs'),
(102558, 'spell_dru_berserk'),
(102558, 'spell_dru_berserk_extension'),
(102558, 'spell_dru_talent_effects'),
(164812, 'spell_dru_talent_effects'),
(192081, 'spell_dru_ironfur_gift'),
(197626, 'spell_dru_star_cascade_guardian_starsurge'),
(203962, 'spell_dru_blood_frenzy'),
(204066, 'spell_dru_talent_effects'),
(372505, 'spell_dru_guardian_running_shield'),
(393414, 'spell_dru_ursocs_guidance'),
(425217, 'spell_dru_boundless_moonlight'),
(1251407, 'spell_dru_persistence_buff'),
(1269617, 'spell_dru_wild_guardian_vicious_brambles'),
(1269658, 'spell_dru_wild_guardian_cast'),
(1278800, 'spell_dru_guardian_running_shield'),
(1292031, 'spell_dru_dream_guide'),
(1301157, 'spell_dru_rampant_thorn'),
(1310213, 'spell_dru_rampant_thorn_driver');
