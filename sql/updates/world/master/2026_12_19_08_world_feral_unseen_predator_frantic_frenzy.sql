-- Feral: Ferocious Bite 22568 and Ravage 441591 carry Taste for Blood 384665 (during Tiger's Fury), Blood Spattered 1244532 and
-- Unseen Predator 1263657 (Unseen Slash 1263890 + 1271863 or Unseen Swipe 1263908); Tiger's Fury 5217 arms Stalking Predator
-- 1263962 (Unseen Predator 1263660), spent by the cast combo point generators; Tiger's Tenacity 391872 procs on Tiger's Fury and
-- its 391873 charges on finishers; Rip 1079 applies Tear 391356 (Rip and Tear 391347), whose tick is the share of Rip's tick it carries; Frantic Frenzy 1243807 strikes with 1244079
-- and grants 1278969's combo point per strike; Double-Clawed Rake 391700 puts Rake's bleed on another enemy; Gift of the Wild
-- 1262034 raises Mark of the Wild 1126 on the druid; Well-Honed Instincts 396425 casts Frenzied Regeneration; the target-less copy of a bleed effect (1244079, 1271863) deals nothing.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dru_ferocious_bite_talents','spell_dru_unseen_attack',
    'spell_dru_unseen_slash_bleed','spell_dru_tigers_fury_stalking_predator','spell_dru_stalking_predator_consume','spell_dru_no_proc',
    'spell_dru_tigers_tenacity','spell_dru_tigers_tenacity_finisher','spell_dru_rip_and_tear','spell_dru_frantic_frenzy',
    'spell_dru_tooltip_bleed_copy','spell_dru_tear','spell_dru_double_clawed_rake','spell_dru_mark_of_the_wild_gift',
    'spell_dru_well_honed_instincts');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(22568,'spell_dru_ferocious_bite_talents'),
(441591,'spell_dru_ferocious_bite_talents'),
(1263890,'spell_dru_unseen_attack'),
(1263908,'spell_dru_unseen_attack'),
(1271863,'spell_dru_unseen_slash_bleed'),
(5217,'spell_dru_tigers_fury_stalking_predator'),
(5221,'spell_dru_stalking_predator_consume'),
(1822,'spell_dru_stalking_predator_consume'),
(106785,'spell_dru_stalking_predator_consume'),
(202028,'spell_dru_stalking_predator_consume'),
(1263962,'spell_dru_no_proc'),
(1263660,'spell_dru_no_proc'),
(391872,'spell_dru_tigers_tenacity'),
(391873,'spell_dru_tigers_tenacity_finisher'),
(1079,'spell_dru_rip_and_tear'),
(391356,'spell_dru_tear'),
(1243807,'spell_dru_frantic_frenzy'),
(1244079,'spell_dru_tooltip_bleed_copy'),
(1271863,'spell_dru_tooltip_bleed_copy'),
(1822,'spell_dru_double_clawed_rake'),
(1126,'spell_dru_mark_of_the_wild_gift'),
(396425,'spell_dru_well_honed_instincts');
