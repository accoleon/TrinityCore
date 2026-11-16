-- Heroic Leap 6544: its jump effect names jump_charge_params 1912, which had no row, so
-- Spell::EffectJumpCharge returned and nothing moved. 1912 copies row 17 (the earlier Heroic Leap
-- row, still used by other spells): triggerSpellId 52174 is Heroic Leap (Damage) on arrival.
DELETE FROM `jump_charge_params` WHERE `id` = 1912;
INSERT INTO `jump_charge_params` (`id`, `speed`, `treatSpeedAsMoveTimeSeconds`, `unlimitedSpeed`, `minHeight`, `maxHeight`, `spellVisualId`, `progressCurveId`, `parabolicCurveId`, `triggerSpellId`) VALUES
(1912, 0.616, 1, 0, 6, NULL, 50217, NULL, NULL, 52174);
