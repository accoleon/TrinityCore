-- Blood Death Knight: talents, the mastery's shield and the 12.1 class set 4pc that had no script.
-- Bloodied Blade's Strength is in tenths of a percent per stack, as Blood Debt's.
-- Procs of dummy auras: Red Thirst and Rune Mastery on the cast that pays, Umbilicus Eternus and Boiling Point on damage, Bloodied Blade on a parry
-- (hit mask 0x20), Bloody Fortitude on a kill.

DELETE FROM `spell_proc` WHERE `SpellId` IN (205723, 374574, 391519, 434136, 458753, 1265790);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`, `Cooldown`) VALUES
(205723, 2446352, 4, 0, 1, 0, 100, 0),
(374574, 2446352, 4, 0, 1, 0, 100, 0),
(391519, 0, 0, 1, 2, 0, 100, 0),
(434136, 0, 0, 0, 0, 0, 100, 0),
(458753, 0, 0, 0, 0, 32, 100, 500),
(1265790, 0, 0, 1, 2, 0, 100, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (45470, 48792, 55078, 77535, 81141, 114556, 116888, 195181, 205723, 374574, 391517, 391519, 434136, 458753, 460499, 1265790, 1265982, 1310571);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((49576, 'spell_dk_bone_collector'), (108199, 'spell_dk_bone_collector'), (433925, 'spell_dk_thrill_of_blood'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(45470, 'spell_dk_death_strike_heal'),
(48792, 'spell_dk_icebound_fortitude'),
(49576, 'spell_dk_bone_collector'),
(55078, 'spell_dk_blood_plague'),
(77535, 'spell_dk_blood_shield'),
(81141, 'spell_dk_crimson_scourge_buff'),
(108199, 'spell_dk_bone_collector'),
(114556, 'spell_dk_purgatory'),
(116888, 'spell_dk_shroud_of_purgatory'),
(195181, 'spell_dk_bone_shield'),
(205723, 'spell_dk_red_thirst'),
(374574, 'spell_dk_rune_mastery'),
(391517, 'spell_dk_umbilicus_eternus_talent'),
(391519, 'spell_dk_umbilicus_eternus'),
(433925, 'spell_dk_thrill_of_blood'),
(434136, 'spell_dk_bloody_fortitude'),
(458753, 'spell_dk_bloodied_blade'),
(460499, 'spell_dk_blood_debt'),
(1265790, 'spell_dk_boiling_point'),
(1265982, 'spell_dk_boiling_point_echo'),
(1310571, 'spell_dk_bloody_demise');
