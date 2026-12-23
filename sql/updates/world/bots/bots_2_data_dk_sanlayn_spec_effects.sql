-- Vampiric Strike 433895 deals EFFECT_0 for Unholy and EFFECT_4 for the other specs; its heal 434422 takes its percent from EFFECT_1 (Unholy)
-- or EFFECT_2; Gift of the San'layn 434153 carries Unholy's 80% and the other specs' 200% Essence of the Blood Queen modifiers.
-- Death Knight Blood 12.1 Class Set 2pc 1296650: Death Strike 49998 stacks Blood Debt 1310372, Marrowrend 195182 consumes it at 10.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (434153, 434422, 1310372);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((49998, 'spell_dk_blood_12_1_class_set_2pc'), (195182, 'spell_dk_blood_12_1_class_set_2pc'), (433895, 'spell_dk_vampiric_strike_spec_damage'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(49998, 'spell_dk_blood_12_1_class_set_2pc'),
(195182, 'spell_dk_blood_12_1_class_set_2pc'),
(433895, 'spell_dk_vampiric_strike_spec_damage'),
(434153, 'spell_dk_gift_of_the_sanlayn_spec'),
(434422, 'spell_dk_vampiric_strike_heal'),
(1310372, 'spell_dk_blood_debt');
