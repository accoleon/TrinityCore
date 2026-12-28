-- Feral: Ferocious Bite 22568 and Ravage 441591 carry Taste for Blood 384665 (during Tiger's Fury), Blood Spattered 1244532 and
-- Unseen Predator 1263657 (Unseen Slash 1263890 + 1271863 or Unseen Swipe 1263908); Tiger's Fury 5217 arms Stalking Predator
-- 1263962 (Unseen Predator 1263660), spent by the cast combo point generators; Tiger's Tenacity 391872 procs on Tiger's Fury and
-- its 391873 charges on finishers; Rip 1079 applies Tear 391356 (Rip and Tear 391347), whose tick is the share of Rip's tick it carries; Frantic Frenzy 1243807 strikes with 1244079
-- and grants 1278969's combo point per strike; Double-Clawed Rake 391700 puts Rake's bleed on another enemy; Gift of the Wild
-- 1262034 raises Mark of the Wild 1126 on the druid; Well-Honed Instincts 396425 casts Frenzied Regeneration; the target-less copy of a bleed effect (1244079, 1271863, 274838) deals nothing.
-- The bleeds of Feral Frenzy 274838 and Frantic Frenzy 1244079 keep the Tiger's Fury periodic bonus they were applied under.
-- Predatory Swiftness 16974 grants 69369 on finishers; Aessina's Renewal 474678 heals on a hit over its health share; Fount of
-- Strength 441675 raises maximum health during Frenzied Regeneration 22842; Wildshape Mastery 441678 acts on Bear Form 5487 and 441686;
-- Heart of the Wild's Cat Form Feral Frenzy 1261868 strikes with 274838 at Heart of the Wild's multiplier; Ashamane's Guidance 391548
-- teaches its Incarnation 1244546 and Convoke the Spirits 391538 modifiers; Pouncing Strikes 390772 empowers Shred 5221 from stealth.

DELETE FROM `spell_learn_spell` WHERE `entry`=391548;
INSERT INTO `spell_learn_spell` (`entry`, `SpellID`) VALUES
(391548, 391538),
(391548, 1244546);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1126, 16974, 274838, 391356, 391872, 391873, 396425, 441686, 474678, 1243807, 1244079, 1261868, 1263660, 1263890, 1263908, 1263962, 1271863);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((1079, 'spell_dru_rip_and_tear'), (1822, 'spell_dru_double_clawed_rake'), (1822, 'spell_dru_stalking_predator_consume'), (5217, 'spell_dru_tigers_fury_stalking_predator'), (5221, 'spell_dru_shred_pouncing_strikes'), (5221, 'spell_dru_stalking_predator_consume'), (5487, 'spell_dru_bear_form_wildshape_mastery'), (22568, 'spell_dru_ferocious_bite_talents'), (22842, 'spell_dru_frenzied_regeneration_fount_of_strength'), (106785, 'spell_dru_stalking_predator_consume'), (202028, 'spell_dru_stalking_predator_consume'), (441591, 'spell_dru_ferocious_bite_talents'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1079, 'spell_dru_rip_and_tear'),
(1126, 'spell_dru_mark_of_the_wild_gift'),
(1822, 'spell_dru_double_clawed_rake'),
(1822, 'spell_dru_stalking_predator_consume'),
(5217, 'spell_dru_tigers_fury_stalking_predator'),
(5221, 'spell_dru_shred_pouncing_strikes'),
(5221, 'spell_dru_stalking_predator_consume'),
(5487, 'spell_dru_bear_form_wildshape_mastery'),
(16974, 'spell_dru_predatory_swiftness'),
(22568, 'spell_dru_ferocious_bite_talents'),
(22842, 'spell_dru_frenzied_regeneration_fount_of_strength'),
(106785, 'spell_dru_stalking_predator_consume'),
(202028, 'spell_dru_stalking_predator_consume'),
(274838, 'spell_dru_feral_frenzy_strike'),
(274838, 'spell_dru_tigers_fury_bleed_snapshot'),
(274838, 'spell_dru_tooltip_bleed_copy'),
(391356, 'spell_dru_tear'),
(391872, 'spell_dru_tigers_tenacity'),
(391873, 'spell_dru_tigers_tenacity_finisher'),
(396425, 'spell_dru_well_honed_instincts'),
(441591, 'spell_dru_ferocious_bite_talents'),
(441686, 'spell_dru_wildshape_mastery_bear'),
(474678, 'spell_dru_aessinas_renewal'),
(1243807, 'spell_dru_frantic_frenzy'),
(1244079, 'spell_dru_tigers_fury_bleed_snapshot'),
(1244079, 'spell_dru_tooltip_bleed_copy'),
(1261868, 'spell_dru_feral_frenzy'),
(1263660, 'spell_dru_no_proc'),
(1263890, 'spell_dru_unseen_attack'),
(1263908, 'spell_dru_unseen_attack'),
(1263962, 'spell_dru_no_proc'),
(1271863, 'spell_dru_tooltip_bleed_copy');
