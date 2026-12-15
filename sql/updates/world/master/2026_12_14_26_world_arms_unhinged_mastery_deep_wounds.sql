-- Arms: Unhinged 386628 (every 2 Bladestorm strikes cast a Mortal Strike).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_bladestorm_unhinged','spell_warr_bladestorm_strike_unhinged','spell_warr_mastery_deep_wounds_periodic');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(446035,'spell_warr_bladestorm_unhinged'),
(227847,'spell_warr_bladestorm_unhinged'),
(50622,'spell_warr_bladestorm_strike_unhinged');

-- Retribution: Tempest of the Lightbringer 383396's wave is 224239 at the talent's percent of Divine Storm's damage.
DELETE FROM `spell_script_names` WHERE `ScriptName`='spell_pal_tempest_of_the_lightbringer_wave';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(224239,'spell_pal_tempest_of_the_lightbringer_wave');
