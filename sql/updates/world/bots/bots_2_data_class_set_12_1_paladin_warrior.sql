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
-- the spender's cast (its applied modifiers show the Divine Purpose it consumed): melee ability, helpful or harmful spell
-- Judgment's damage (damage class melee) and Holy Light's heal; the script rolls each spell's chance
-- Mortal Strike and Overpower hits; the DB2 proc type (melee ability) and its 500 ms recovery
-- the spell the modifier applied to (Slam / Heroic Strike word 0 0x200000, Shield Slam word 1 0x200)
-- the upgraded Slam's cast (Slam / Heroic Strike word 0 0x200000), not any melee ability

DELETE FROM `spell_proc` WHERE `SpellId` IN (1269391, 1296657, 1296660, 1296661, 1300670, 1300681);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `AttributesMask`, `Chance`) VALUES
(1269391, 4, 2097152, 0, 0, 7, 1, 0, 100),
(1296657, 10, 0, 0, 16400, 3, 2, 0, 100),
(1296660, 10, 0, 0, 81936, 7, 1, 0, 100),
(1296661, 10, 0, 0, 81936, 7, 1, 0, 100),
(1300670, 4, 2097152, 0, 0, 1, 2, 8, 100),
(1300681, 4, 0, 512, 0, 1, 2, 8, 100);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (156287, 1269314, 1296657, 1296660, 1296661, 1300670, 1300681, 1306923);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1464, 'spell_warr_arms_12_1_class_set_2pc_slam'), (6572, 'spell_warr_protection_12_1_class_set_revenge'), (23881, 'spell_warr_fury_12_1_class_set_4pc'), (85288, 'spell_warr_fury_12_1_class_set_2pc'), (335096, 'spell_warr_fury_12_1_class_set_4pc'), (335097, 'spell_warr_fury_12_1_class_set_2pc'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1464, 'spell_warr_arms_12_1_class_set_2pc_slam'),
(6572, 'spell_warr_protection_12_1_class_set_revenge'),
(23881, 'spell_warr_fury_12_1_class_set_4pc'),
(85288, 'spell_warr_fury_12_1_class_set_2pc'),
(156287, 'spell_warr_protection_12_1_class_set_ravager'),
(335096, 'spell_warr_fury_12_1_class_set_4pc'),
(335097, 'spell_warr_fury_12_1_class_set_2pc'),
(1269314, 'spell_warr_master_of_warfare'),
(1296657, 'spell_pal_holy_12_1_class_set_4pc'),
(1296660, 'spell_pal_retribution_12_1_class_set_2pc'),
(1296661, 'spell_pal_retribution_12_1_class_set_4pc'),
(1300670, 'spell_warr_12_1_class_set_spent_buff'),
(1300681, 'spell_warr_12_1_class_set_spent_buff'),
(1306923, 'spell_pal_divine_arbiter_12_1');
