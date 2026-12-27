-- Blood Death Knight: talents, the mastery's shield and the 12.1 class set 4pc that had no script.
-- Bloodied Blade's Strength is in tenths of a percent per stack, as Blood Debt's.
-- Procs of dummy auras: Red Thirst and Rune Mastery on the cast, Umbilicus Eternus and Boiling Point on damage, Bloodied Blade on a parry
-- (hit mask 0x20), Bloody Fortitude on a kill. Incite Terror on the damage of Heart Strike and Vampiric Strike (family mask 0x1000000) or of
-- Scourge Strike and Clawing Shadows (0x8000000 in the second mask), not of every melee ability.
-- Death's Reach on a kill that yields experience or honor (attribute 1).
-- Vampiric Aura: while Lichborne lasts the areatrigger 31915, 12 yd around the death knight, shares its Leech.

DELETE FROM `spell_proc` WHERE `SpellId` IN (205723, 276079, 374574, 391519, 434136, 434151, 458753, 1265790);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `Chance`, `Cooldown`) VALUES
(205723, 2446352, 4, 0, 1, 0, 100, 0),
(374574, 2446352, 4, 0, 1, 0, 100, 0),
(391519, 0, 0, 1, 2, 0, 100, 0),
(434136, 0, 0, 0, 0, 0, 100, 0),
(458753, 0, 0, 0, 0, 32, 100, 500),
(1265790, 0, 0, 1, 2, 0, 100, 0);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellTypeMask`, `SpellPhaseMask`, `Chance`) VALUES
(434151, 15, 16777216, 134217728, 1, 2, 100);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `AttributesMask`, `Chance`) VALUES
(276079, 2, 1, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (45470, 48792, 55078, 77535, 81141, 114556, 116888, 195181, 205723, 374574, 391517, 391519, 434136, 458753, 460499, 1265790, 1265982, 1310571);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((49576, 'spell_dk_bone_collector'), (108199, 'spell_dk_bone_collector'), (433895, 'spell_dk_heartbreaker'), (433925, 'spell_dk_thrill_of_blood'), (49039, 'spell_dk_lichborne_vampiric_aura'), (276079, 'spell_dk_deaths_reach'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(45470, 'spell_dk_death_strike_heal'),
(48792, 'spell_dk_icebound_fortitude'),
(49039, 'spell_dk_lichborne_vampiric_aura'),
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
(276079, 'spell_dk_deaths_reach'),
(433895, 'spell_dk_heartbreaker'),
(433925, 'spell_dk_thrill_of_blood'),
(434136, 'spell_dk_bloody_fortitude'),
(458753, 'spell_dk_bloodied_blade'),
(460499, 'spell_dk_blood_debt'),
(1265790, 'spell_dk_boiling_point'),
(1265982, 'spell_dk_boiling_point_echo'),
(1310571, 'spell_dk_bloody_demise');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=31915 AND `IsCustom`=0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(31915, 0, 31915, 0, 12, 12, 'at_dk_vampiric_aura');

DELETE FROM `areatrigger_template` WHERE `Id`=31915 AND `IsCustom`=0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`) VALUES
(31915, 0, 1);
