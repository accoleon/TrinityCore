-- Feral: Primal Wrath 285381 scales its direct damage and applies Rip 1079 by the combo points it spends; Soul of the Forest
-- 158476 refunds Energy per combo point on the Cat Form finishers; Berserk 106951 adds a combo point to a cast generator;
-- Primal Fury 159286 procs on a critical strike of a combo point generator only; Killing Strikes 441824 procs on Ravage
-- 441591 and arms Ravage on the first Tiger's Fury 5217 after entering combat; Tiger's Fury grants Savage Fury 449646; Frantic
-- Momentum 391875 and Sudden Ambush 384667 proc on finishers by combo points spent; Sudden Ambush 1244483 is spent by the Rake,
-- Shred or Swipe it empowers; Claw Rampage 441835 makes Ravage from Shred or Swipe during Berserk; Ferocious Bite and Ravage
-- apply Sabertooth 391722 and strike the other enemies with Rampant Ferocity 391710; Ravage applies Dreadful Wound 441812.
-- Primal Fury: a critical strike only (HitMask 2), once per cast (100 ms), on the client's proc flags.
-- Killing Strikes: the client's row (melee ability, 101 %, no cooldown) generates no proc entry; the script keeps Ravage only.
-- Sudden Ambush 1244483 and Apex Predator's Craving 391882: the one charge drops on the cast their spell modifiers apply to
-- (Rake, Shred, Swipe; Ferocious Bite), not 15 s of free bites.

DELETE FROM `spell_proc` WHERE `SpellId` IN (159286, 391882, 441824, 1244483);
INSERT INTO `spell_proc` (`SpellId`, `ProcFlags`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `Chance`, `Cooldown`, `Charges`) VALUES
(159286, 0, 1, 2, 2, 0, 100, 100, 0),
(391882, 0, 1, 1, 0, 8, 100, 0, 1),
(441824, 16, 1, 2, 0, 0, 100, 0, 0),
(1244483, 0, 1, 1, 0, 8, 100, 0, 1);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (155625, 159286, 285381, 384667, 391710, 391875, 441824, 441835);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1079, 'spell_dru_soul_of_the_forest_cat'), (1822, 'spell_dru_berserk_combo_generator'), (5217, 'spell_dru_tigers_fury_killing_strikes'), (5221, 'spell_dru_berserk_combo_generator'), (22568, 'spell_dru_ferocious_bite_secondary'), (22568, 'spell_dru_soul_of_the_forest_cat'), (22570, 'spell_dru_soul_of_the_forest_cat'), (106785, 'spell_dru_berserk_combo_generator'), (202028, 'spell_dru_berserk_combo_generator'), (441591, 'spell_dru_ferocious_bite_secondary'), (441591, 'spell_dru_ravage_dreadful_wound'), (441591, 'spell_dru_soul_of_the_forest_cat'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1079, 'spell_dru_soul_of_the_forest_cat'),
(1822, 'spell_dru_berserk_combo_generator'),
(5217, 'spell_dru_tigers_fury_killing_strikes'),
(5221, 'spell_dru_berserk_combo_generator'),
(22568, 'spell_dru_ferocious_bite_secondary'),
(22568, 'spell_dru_soul_of_the_forest_cat'),
(22570, 'spell_dru_soul_of_the_forest_cat'),
(106785, 'spell_dru_berserk_combo_generator'),
(155625, 'spell_dru_berserk_combo_generator'),
(159286, 'spell_dru_primal_fury'),
(202028, 'spell_dru_berserk_combo_generator'),
(285381, 'spell_dru_primal_wrath'),
(285381, 'spell_dru_soul_of_the_forest_cat'),
(384667, 'spell_dru_finisher_chance_per_combo_point'),
(391710, 'spell_dru_rampant_ferocity'),
(391875, 'spell_dru_finisher_chance_per_combo_point'),
(441591, 'spell_dru_ferocious_bite_secondary'),
(441591, 'spell_dru_ravage_dreadful_wound'),
(441591, 'spell_dru_soul_of_the_forest_cat'),
(441824, 'spell_dru_killing_strikes'),
(441835, 'spell_dru_claw_rampage');
