-- 12.1 class set bonuses of Retribution, Holy (paladin), Arms, Fury and Protection (warrior): the dummy effects' scripts and
-- the procs that drive them.
-- Retribution 2pc 1296660: a spender that consumes Divine Purpose grants Divine Power 1305230.
-- Retribution 4pc 1296661: consuming Divine Purpose arms Divine Arbiter 1306923 on the other spender group; its area
-- effect skips the primary target.
-- Holy 4pc 1296657: Judgment 275773 and Holy Light 82326 grant Infusion of Light 54149 by chance.
-- Arms 2pc 1296643: Slam and Heroic Strike also deal Concussive Slam 1300660.
-- Arms 4pc 1296644: only Mortal Strike (class flag 0x2000000) and Overpower (0x4) stack Winding Up 1300670.
-- Winding Up 1300670 and Vengeful Shield 1300681 (Protection 2pc): the next Slam / Shield Slam spends every stack.
-- Fury 2pc 1296645 / 4pc 1296646: Raging Blow extends Recklessness, Bloodthirst raises its critical strike chance.
-- Protection 2pc 1296647 / 4pc 1296648: a free Revenge grants Vengeful Shield; free Revenge and Ravager bleed with 1300690.
-- Master of Warfare 1269314: the Slam upgrade's chance (a pseudo-random distribution averaging 20% a use); the upgrade 1269391 is spent by the Slam (Heroic Strike) cast only.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_pal_retribution_12_1_class_set_2pc',
    'spell_pal_retribution_12_1_class_set_4pc','spell_pal_holy_12_1_class_set_4pc','spell_warr_arms_12_1_class_set_2pc_slam',
    'spell_warr_12_1_class_set_spent_buff','spell_warr_fury_12_1_class_set_2pc','spell_warr_fury_12_1_class_set_4pc',
    'spell_warr_protection_12_1_class_set_revenge','spell_warr_protection_12_1_class_set_ravager','spell_warr_master_of_warfare',
    'spell_pal_divine_arbiter_12_1');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1296660, 'spell_pal_retribution_12_1_class_set_2pc'),
(1296661, 'spell_pal_retribution_12_1_class_set_4pc'),
(1296657, 'spell_pal_holy_12_1_class_set_4pc'),
(1306923, 'spell_pal_divine_arbiter_12_1'),
(1464, 'spell_warr_arms_12_1_class_set_2pc_slam'),
(1269383, 'spell_warr_arms_12_1_class_set_2pc_slam'),
(1300670, 'spell_warr_12_1_class_set_spent_buff'),
(1300681, 'spell_warr_12_1_class_set_spent_buff'),
(85288, 'spell_warr_fury_12_1_class_set_2pc'),
(335097, 'spell_warr_fury_12_1_class_set_2pc'),
(23881, 'spell_warr_fury_12_1_class_set_4pc'),
(335096, 'spell_warr_fury_12_1_class_set_4pc'),
(6572, 'spell_warr_protection_12_1_class_set_revenge'),
(156287, 'spell_warr_protection_12_1_class_set_ravager'),
(1269314, 'spell_warr_master_of_warfare');

DELETE FROM `spell_proc` WHERE `SpellId` IN (1296660, 1296661, 1296657, 1296644, 1300670, 1300681, 1269391);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`,
    `SpellFamilyMask3`, `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`,
    `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
-- the spender's cast (its applied modifiers show the Divine Purpose it consumed): melee ability, helpful or harmful spell
(1296660, 0, 10, 0, 0, 0, 0, 0x14010, 0, 7, 1, 0, 0, 0, 0, 100, 0, 0),
(1296661, 0, 10, 0, 0, 0, 0, 0x14010, 0, 7, 1, 0, 0, 0, 0, 100, 0, 0),
-- Judgment's damage (damage class melee) and Holy Light's heal; the script rolls each spell's chance
(1296657, 0, 10, 0, 0, 0, 0, 0x4010, 0, 3, 2, 0, 0, 0, 0, 100, 0, 0),
-- Mortal Strike and Overpower hits; the DB2 proc type (melee ability) and its 500 ms recovery
(1296644, 0, 4, 0x2000004, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 100, 500, 0),
-- the spell the modifier applied to (Slam / Heroic Strike word 0 0x200000, Shield Slam word 1 0x200)
(1300670, 0, 4, 0x200000, 0, 0, 0, 0, 0, 1, 2, 0, 0x8, 0, 0, 100, 0, 0),
(1300681, 0, 4, 0, 0x200, 0, 0, 0, 0, 1, 2, 0, 0x8, 0, 0, 100, 0, 0),
-- the upgraded Slam's cast (Slam / Heroic Strike word 0 0x200000), not any melee ability
(1269391, 0, 4, 0x200000, 0, 0, 0, 0, 0, 7, 1, 0, 0, 0, 0, 100, 0, 0);
