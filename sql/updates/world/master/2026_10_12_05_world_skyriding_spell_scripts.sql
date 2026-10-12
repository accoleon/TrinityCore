-- item 448 slice B: skyriding spell scripts (stefalwow @ 33d5265bc037 sql/custom/world/Spells/SkyRiding.sql)
-- The scripts are no-ops unless worldserver.conf Skyriding.Enable = 1.
-- 386451 (stefalwow binds it to spell_af_skyward_ascent) dropped: its EFFECT_0 is APPLY_AURA 408, not DUMMY - the hook never bound.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_switch_flight','spell_af_skyward_ascent','spell_af_surge_forward','spell_af_whirling_surge','spell_dragonriding_launch_boost','spell_dragonrider_energy','spell_af_energy','spell_dragonriding','spell_lightning_rush','spell_af_static_charge','spell_af_swap_lightning_rush','spell_af_swap_whirling_surge');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(436854, 'spell_switch_flight'),
(374763, 'spell_af_skyward_ascent'),
(372610, 'spell_af_skyward_ascent'),
(372608, 'spell_af_surge_forward'),
(361584, 'spell_af_whirling_surge'),
(372771, 'spell_dragonrider_energy'),
(372773, 'spell_af_energy'),
(406095, 'spell_dragonriding'),
(392752, 'spell_dragonriding_launch_boost'),
(418592, 'spell_lightning_rush'),
(406095, 'spell_af_static_charge'),
(447982, 'spell_af_swap_lightning_rush'),
(447981, 'spell_af_swap_whirling_surge');
