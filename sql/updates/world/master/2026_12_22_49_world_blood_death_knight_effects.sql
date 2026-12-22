-- Blood Death Knight: talents, the mastery's shield and the 12.1 class set 4pc that had no script.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_blood_plague','spell_dk_blood_shield','spell_dk_bloodied_blade','spell_dk_bloody_demise','spell_dk_bloody_fortitude','spell_dk_boiling_point','spell_dk_boiling_point_echo','spell_dk_bone_collector','spell_dk_bone_shield','spell_dk_crimson_scourge_buff','spell_dk_dancing_rune_weapon_blood_beast','spell_dk_death_strike_heal','spell_dk_icebound_fortitude','spell_dk_purgatory','spell_dk_red_thirst','spell_dk_rune_mastery','spell_dk_shroud_of_purgatory','spell_dk_thrill_of_blood','spell_dk_umbilicus_eternus','spell_dk_umbilicus_eternus_talent');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(45470,'spell_dk_death_strike_heal'),
(77535,'spell_dk_blood_shield'),
(81256,'spell_dk_dancing_rune_weapon_blood_beast'),
(195181,'spell_dk_bone_shield'),
(205723,'spell_dk_red_thirst'),
(391517,'spell_dk_umbilicus_eternus_talent'),
(391519,'spell_dk_umbilicus_eternus'),
(114556,'spell_dk_purgatory'),
(116888,'spell_dk_shroud_of_purgatory'),
(458753,'spell_dk_bloodied_blade'),
(1265790,'spell_dk_boiling_point'),
(1265982,'spell_dk_boiling_point_echo'),
(81141,'spell_dk_crimson_scourge_buff'),
(48792,'spell_dk_icebound_fortitude'),
(434136,'spell_dk_bloody_fortitude'),
(374574,'spell_dk_rune_mastery'),
(55078,'spell_dk_blood_plague'),
(49576,'spell_dk_bone_collector'),
(108199,'spell_dk_bone_collector'),
(1310571,'spell_dk_bloody_demise'),
(433925,'spell_dk_thrill_of_blood');
-- Bloodied Blade's Strength is in tenths of a percent per stack, as Blood Debt's.
DELETE FROM `spell_script_names` WHERE `spell_id`=460499 AND `ScriptName`='spell_dk_blood_debt';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(460499,'spell_dk_blood_debt');
-- Procs of dummy auras: Red Thirst and Rune Mastery on the cast that pays, Umbilicus Eternus and Boiling Point on damage, Bloodied Blade on a parry
-- (hit mask 0x20), Bloody Fortitude on a kill.
DELETE FROM `spell_proc` WHERE `SpellId` IN (205723,374574,391519,458753,1265790,434136);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(205723,0,0,0,0,0,0,2446352,4,0,1,0,0,0,0,100,0,0),
(374574,0,0,0,0,0,0,2446352,4,0,1,0,0,0,0,100,0,0),
(391519,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,0,0),
(458753,0,0,0,0,0,0,0,0,0,0,32,0,0,0,100,500,0),
(1265790,0,0,0,0,0,0,0,0,1,2,0,0,0,0,100,0,0),
(434136,0,0,0,0,0,0,0,0,0,0,0,0,0,0,100,0,0);
