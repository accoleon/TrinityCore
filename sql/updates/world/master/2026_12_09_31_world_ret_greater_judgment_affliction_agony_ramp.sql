-- Retribution: Greater Judgment 231663 applies the Judgment debuff 197277 from Judgment 20271 and Divine Toll's Judgment 406957
-- (two stacks with Highlord's Wrath); each Holy Power spender that hits the target spends one stack. Light Within 1261111 sets
-- Avenging Wrath's Final Verdict / Divine Storm modifier (effect 11).
-- Affliction: Agony 980 gains a stack per tick and keeps its stacks when refreshed; Death's Embrace 234876 on Agony, Corruption,
-- Unstable Affliction and Drain Soul.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_greater_judgment_ret','spell_pal_judgment_debuff',
    'spell_pal_avenging_wrath_light_within','spell_warl_agony_stacks');
DELETE FROM `spell_script_names` WHERE `spell_id`=198590 AND `ScriptName`='spell_warl_deaths_embrace_dots';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(20271,'spell_pal_greater_judgment_ret'),
(406957,'spell_pal_greater_judgment_ret'),
(197277,'spell_pal_judgment_debuff'),
(31884,'spell_pal_avenging_wrath_light_within'),
(454351,'spell_pal_avenging_wrath_light_within'),
(1316624,'spell_pal_avenging_wrath_light_within'),
(980,'spell_warl_agony_stacks'),
(198590,'spell_warl_deaths_embrace_dots');

-- 197277: the client's taken-hit proc flags and the effect 0 class mask; the spender spends a stack, not the aura
-- (PROC_ATTR_USE_STACKS_FOR_CHARGES 0x10), damage only (SpellTypeMask 1), at hit (SpellPhaseMask 2).
DELETE FROM `spell_proc` WHERE `SpellId`=197277;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,
    `ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(197277,0,10,0x20000000,0x00121000,0x01000000,0x00010000,664096,0,1,2,0,0x10,0,0,100,0,0);
