-- Retribution: Greater Judgment 231663 applies the Judgment debuff 197277 from Judgment 20271 and Divine Toll's Judgment 406957
-- (two stacks with Highlord's Wrath); each Holy Power spender that hits the target spends one stack. Light Within 1261111 sets
-- Avenging Wrath's Final Verdict / Divine Storm modifier (effect 11).
-- Affliction: Agony 980 gains a stack per tick and keeps its stacks when refreshed; Death's Embrace 234876 on Agony, Corruption,
-- Unstable Affliction and Drain Soul.
-- 197277: the client's taken-hit proc flags and the effect 0 class mask; the spender spends a stack, not the aura
-- (PROC_ATTR_USE_STACKS_FOR_CHARGES 0x10), damage only (SpellTypeMask 1), at hit (SpellPhaseMask 2).

DELETE FROM `spell_proc` WHERE `SpellId`=197277;
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(197277, 10, 536870912, 1183744, 16777216, 65536, 664096, 1, 2, 16, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (197277, 1316624);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((980, 'spell_warl_agony_stacks'), (20271, 'spell_pal_greater_judgment_ret'), (31884, 'spell_pal_avenging_wrath_light_within'), (198590, 'spell_warl_deaths_embrace_dots'), (406957, 'spell_pal_greater_judgment_ret'), (454351, 'spell_pal_avenging_wrath_light_within'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(980, 'spell_warl_agony_stacks'),
(20271, 'spell_pal_greater_judgment_ret'),
(31884, 'spell_pal_avenging_wrath_light_within'),
(197277, 'spell_pal_judgment_debuff'),
(198590, 'spell_warl_deaths_embrace_dots'),
(406957, 'spell_pal_greater_judgment_ret'),
(454351, 'spell_pal_avenging_wrath_light_within'),
(1316624, 'spell_pal_avenging_wrath_light_within');
