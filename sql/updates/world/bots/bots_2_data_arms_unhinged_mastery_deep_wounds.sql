-- Arms: Unhinged 386628 (every 2 Bladestorm strikes cast a Mortal Strike); a Bladestorm strike 50622 gives Rage to Fury only.
-- Retribution: Tempest of the Lightbringer 383396's wave is 224239 at the talent's percent of Divine Storm's damage.

DELETE FROM `spell_script_names` WHERE `spell_id`=224239;
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((50622, 'spell_warr_bladestorm_strike_rage'), (50622, 'spell_warr_bladestorm_strike_unhinged'), (227847, 'spell_warr_bladestorm_unhinged'), (446035, 'spell_warr_bladestorm_unhinged'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(50622, 'spell_warr_bladestorm_strike_rage'),
(50622, 'spell_warr_bladestorm_strike_unhinged'),
(224239, 'spell_pal_tempest_of_the_lightbringer_wave'),
(227847, 'spell_warr_bladestorm_unhinged'),
(446035, 'spell_warr_bladestorm_unhinged');
