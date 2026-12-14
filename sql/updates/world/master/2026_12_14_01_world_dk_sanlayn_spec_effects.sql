-- Vampiric Strike 433895 deals EFFECT_0 for Unholy and EFFECT_4 for the other specs; its heal 434422 takes its percent from EFFECT_1 (Unholy)
-- or EFFECT_2; Gift of the San'layn 434153 carries Unholy's 80% and the other specs' 200% Essence of the Blood Queen modifiers.
-- Death Knight Blood 12.1 Class Set 2pc 1296650: Death Strike 49998 stacks Blood Debt 1310372, Marrowrend 195182 consumes it at 10.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_vampiric_strike_spec_damage','spell_dk_vampiric_strike_heal','spell_dk_gift_of_the_sanlayn_spec','spell_dk_blood_12_1_class_set_2pc','spell_dk_blood_debt');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(433895,'spell_dk_vampiric_strike_spec_damage'),
(434422,'spell_dk_vampiric_strike_heal'),
(434153,'spell_dk_gift_of_the_sanlayn_spec'),
(49998,'spell_dk_blood_12_1_class_set_2pc'),
(195182,'spell_dk_blood_12_1_class_set_2pc'),
(1310372,'spell_dk_blood_debt');
