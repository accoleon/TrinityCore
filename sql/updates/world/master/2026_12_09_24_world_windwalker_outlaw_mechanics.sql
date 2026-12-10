-- Windwalker Monk: Combo Strikes mastery and Hit Combo, Dual Threat, Combo Breaker, Blackout Kick cooldown reduction,
-- Rushing Wind Kick, the Whirling Dragon Punch enabler and Zenith's Rising Sun Kick reset.
-- Outlaw Rogue: combo point scaling of Dispatch and Between the Eyes, the Roll the Bones sets, Opportunity and Pistol Shot
-- (Fan the Hammer, Quick Draw).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_mastery_combo_strikes','spell_monk_dual_threat',
    'spell_monk_dual_threat_damage','spell_monk_combo_breaker','spell_monk_combo_breaker_buff','spell_monk_blackout_kick_windwalker',
    'spell_monk_rushing_wind_kick','spell_monk_whirling_dragon_punch_enabler','spell_monk_zenith',
    'spell_rog_finisher_combo_point_damage','spell_rog_roll_the_bones_sets','spell_rog_sinister_strike_opportunity',
    'spell_rog_opportunity_buff','spell_rog_pistol_shot_opportunity');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(115636, 'spell_monk_mastery_combo_strikes'),
(451823, 'spell_monk_dual_threat'),
(451839, 'spell_monk_dual_threat_damage'),
(100780, 'spell_monk_combo_breaker'),
(116768, 'spell_monk_combo_breaker_buff'),
(100784, 'spell_monk_blackout_kick_windwalker'),
(467307, 'spell_monk_rushing_wind_kick'),
(107428, 'spell_monk_whirling_dragon_punch_enabler'),
(113656, 'spell_monk_whirling_dragon_punch_enabler'),
(1249625, 'spell_monk_zenith'),
(2098, 'spell_rog_finisher_combo_point_damage'),
(315341, 'spell_rog_finisher_combo_point_damage'),
(1214909, 'spell_rog_roll_the_bones_sets'),
(193315, 'spell_rog_sinister_strike_opportunity'),
(195627, 'spell_rog_opportunity_buff'),
(185763, 'spell_rog_pistol_shot_opportunity');
