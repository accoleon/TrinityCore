-- Vampiric Strike 433895 deals EFFECT_0 for Unholy and EFFECT_4 for the other specs; its heal 434422 takes its percent from EFFECT_1 (Unholy)
-- or EFFECT_2; Gift of the San'layn 434153 carries Unholy's 80% and the other specs' 200% Essence of the Blood Queen modifiers.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_dk_vampiric_strike_spec_damage','spell_dk_vampiric_strike_heal','spell_dk_gift_of_the_sanlayn_spec');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(433895,'spell_dk_vampiric_strike_spec_damage'),
(434422,'spell_dk_vampiric_strike_heal'),
(434153,'spell_dk_gift_of_the_sanlayn_spec');
