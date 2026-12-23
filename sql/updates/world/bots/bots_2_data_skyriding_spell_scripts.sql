-- slice B: skyriding spell scripts (stefalwow @ 33d5265bc037 sql/custom/world/Spells/SkyRiding.sql)
-- The scripts are no-ops unless worldserver.conf Skyriding.Enable = 1.
-- 386451 (stefalwow binds it to spell_af_skyward_ascent) dropped: its EFFECT_0 is APPLY_AURA 408, not DUMMY - the hook never bound.

DELETE FROM `spell_script_names` WHERE `spell_id` IN (361584, 372608, 372610, 372771, 372773, 374763, 392752, 406095, 418592, 436854, 447981, 447982);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(361584, 'spell_af_whirling_surge'),
(372608, 'spell_af_surge_forward'),
(372610, 'spell_af_skyward_ascent'),
(372771, 'spell_dragonrider_energy'),
(372773, 'spell_af_energy'),
(374763, 'spell_af_skyward_ascent'),
(392752, 'spell_dragonriding_launch_boost'),
(406095, 'spell_af_static_charge'),
(406095, 'spell_dragonriding'),
(418592, 'spell_lightning_rush'),
(436854, 'spell_switch_flight'),
(447981, 'spell_af_swap_whirling_surge'),
(447982, 'spell_af_swap_lightning_rush');
