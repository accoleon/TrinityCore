-- Windwalker Monk: Combo Strikes mastery and Hit Combo, Dual Threat, Combo Breaker, Blackout Kick cooldown reduction,
-- Rushing Wind Kick, the Whirling Dragon Punch enabler and Zenith's Rising Sun Kick reset.
-- Outlaw Rogue: combo point scaling of Dispatch and Between the Eyes, the Roll the Bones sets and Keep It Rolling, Opportunity and Pistol Shot
-- (Fan the Hammer, Quick Draw).

DELETE FROM `spell_script_names` WHERE `spell_id` IN (2098, 115636, 116768, 195627, 315341, 381989, 451823, 451839, 1214909, 1249625);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((100780, 'spell_monk_combo_breaker'), (100784, 'spell_monk_blackout_kick_windwalker'), (107428, 'spell_monk_whirling_dragon_punch_enabler'), (113656, 'spell_monk_whirling_dragon_punch_enabler'), (185763, 'spell_rog_pistol_shot_opportunity'), (193315, 'spell_rog_sinister_strike_opportunity'), (467307, 'spell_monk_rushing_wind_kick'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(2098, 'spell_rog_finisher_combo_point_damage'),
(100780, 'spell_monk_combo_breaker'),
(100784, 'spell_monk_blackout_kick_windwalker'),
(107428, 'spell_monk_whirling_dragon_punch_enabler'),
(113656, 'spell_monk_whirling_dragon_punch_enabler'),
(115636, 'spell_monk_mastery_combo_strikes'),
(116768, 'spell_monk_combo_breaker_buff'),
(185763, 'spell_rog_pistol_shot_opportunity'),
(193315, 'spell_rog_sinister_strike_opportunity'),
(195627, 'spell_rog_opportunity_buff'),
(315341, 'spell_rog_finisher_combo_point_damage'),
(381989, 'spell_rog_keep_it_rolling'),
(451823, 'spell_monk_dual_threat'),
(451839, 'spell_monk_dual_threat_damage'),
(467307, 'spell_monk_rushing_wind_kick'),
(1214909, 'spell_rog_roll_the_bones_sets'),
(1249625, 'spell_monk_zenith');
