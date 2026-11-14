-- item 645: Glory of the Vanguard 1267203 (Protection apex talent). DB2 SpellAuraOptions gives ProcTypeMask2=4 (cast successful),
-- chance 101 and two DUMMY effects with no class mask, so it procked on every cast and did nothing. SpellFamilyMask0 0x00080000
-- is set only by the Judgment spells 20271, 275773, 275779 and 406957; AttributesMask 0x2 (PROC_ATTR_TRIGGERED_CAN_PROC) lets the
-- triggered Divine Toll Judgments proc, as Sanctification 432977 does. SpellTypeMask 0x7, SpellPhaseMask 1 = cast.
-- spell_pal_glory_of_the_vanguard rolls 20% for Glory of the Vanguard 1268810; spell_pal_avengers_shield_glory (31935) schedules
-- the bolt 1269175 on the primary target; 1269224 Blaze of Glory is capped by spell_pal_glory_of_the_vanguard_blaze.
-- 53600 keeps spell_pal_shield_of_the_righteous (now with the Valor 1269179 bonus).
DELETE FROM `spell_proc` WHERE `SpellId`=1267203;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1267203,0,10,0x00080000,0,0,0,0,0,0x7,0x1,0,0x2,0,0,0,0,0); -- Glory of the Vanguard: Judgment, triggered included

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1267203,31935,1269175,1269224);
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1267203,'spell_pal_glory_of_the_vanguard'),
(31935,'spell_pal_avengers_shield_glory'),
(1269175,'spell_pal_glory_of_the_vanguard_bolt'),
(1269224,'spell_pal_glory_of_the_vanguard_blaze');
