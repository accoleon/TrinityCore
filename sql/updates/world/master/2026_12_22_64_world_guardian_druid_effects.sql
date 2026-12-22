-- Guardian Druid: talents, hero talents, class set and the Rage of melee attacks taken that had no script.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_thrash_bear_bleed','spell_dru_wild_guardian_vicious_brambles','spell_dru_wild_guardian_cast','spell_dru_berserk_extension','spell_dru_thrash_guardian_procs','spell_dru_star_cascade_guardian_starsurge','spell_dru_rampant_thorn_driver','spell_dru_rampant_thorn','spell_dru_blood_frenzy','spell_dru_bear_form_melee_rage','spell_dru_ursocs_guidance','spell_dru_boundless_moonlight','spell_dru_dream_guide','spell_dru_dream_guide_regrowth','spell_dru_persistence','spell_dru_persistence_buff','spell_dru_talent_effects','spell_dru_ironfur_gift','spell_dru_guardian_running_shield','spell_dru_frenzied_regeneration_guardian');
DELETE FROM `spell_script_names` WHERE `spell_id`=102558 AND `ScriptName`='spell_dru_berserk';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(102558,'spell_dru_berserk'),
(50334,'spell_dru_berserk_extension'),
(102558,'spell_dru_berserk_extension'),
(1269617,'spell_dru_wild_guardian_vicious_brambles'),
(1269658,'spell_dru_wild_guardian_cast'),
(77758,'spell_dru_thrash_guardian_procs'),
(197626,'spell_dru_star_cascade_guardian_starsurge'),
(1310213,'spell_dru_rampant_thorn_driver'),
(1301157,'spell_dru_rampant_thorn'),
(203962,'spell_dru_blood_frenzy'),
(1178,'spell_dru_bear_form_melee_rage'),
(393414,'spell_dru_ursocs_guidance'),
(425217,'spell_dru_boundless_moonlight'),
(1292031,'spell_dru_dream_guide'),
(8936,'spell_dru_dream_guide_regrowth'),
(5487,'spell_dru_persistence'),
(1251407,'spell_dru_persistence_buff'),
(5487,'spell_dru_talent_effects'),
(204066,'spell_dru_talent_effects'),
(102558,'spell_dru_talent_effects'),
(164812,'spell_dru_talent_effects'),
(192081,'spell_dru_ironfur_gift'),
(372505,'spell_dru_guardian_running_shield'),
(1278800,'spell_dru_guardian_running_shield'),
(22842,'spell_dru_frenzied_regeneration_guardian');

-- 1178: a melee attack taken counts when an absorb or a block takes all of it, once per 750 ms.
-- 1278886: damage taken that is not periodic, absorbed or not; the rate is DB2's 3 a minute.
-- 377210: Thrash 77758, its bleed 192090 and Maul.
-- 393414: the Rage a cast spends. 425217: damage done. 1269617: Mangle, Maul, Raze, Ravage.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1178,1278886,377210,393414,425217,1269617);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1178,0,0,0x0,0x0,0x0,0x0,0x28,0x0,0x1,0x2,0x2443,0x0,0x0,0,100,750,0),
(1278886,0,0,0x0,0x0,0x0,0x0,0x0,0x0,0x1,0x2,0x2443,0x0,0x0,0,0,0,0),
(377210,0,7,0x800,0x100,0x8000000,0x0,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
(393414,0,0,0x0,0x0,0x0,0x0,0x0,0x0,0x7,0x1,0x0,0x0,0x0,0,100,0,0),
(425217,0,0,0x0,0x0,0x0,0x0,0x0,0x0,0x1,0x2,0x0,0x0,0x0,0,0,0,0),
(1269617,0,7,0x800,0x40,0x0,0x0,0x10,0x0,0x1,0x2,0x0,0x0,0x0,0,100,0,0);
