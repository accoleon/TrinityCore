-- Beast Mastery: Barbed Scales 469880 (Cobra Shot shortens Barbed Shot's recharge by effect 0 ms) and Scent of Blood 193532
-- (Bestial Wrath restores effect 0's Barbed Shot charges) had no script.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_hun_barbed_scales','spell_hun_bestial_wrath_scent_of_blood');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(469880,'spell_hun_barbed_scales'),
(19574,'spell_hun_bestial_wrath_scent_of_blood');
