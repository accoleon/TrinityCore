-- The native shaman, mage and evoker rotations cast no Bloodlust, Heroism, Time Warp or Fury of the Aspects, so a bot
-- raid fights every boss without the haste window. One rule, first in each row, casts the spell in combat against a
-- victim of at least 80 M maximum health (a raid boss: raid finder trash and adds stay under 50 M) while the bot
-- carries none of the exhaustion auras: Sated 57724, Exhaustion 57723, Temporal Displacement 80354,
-- Exhaustion 390435, Fatigued 264689, Insanity 95809.
-- The same rule belongs at the top of bot_rotations_dsl/native/<spec>.dsl for these specs; a later full recompile of
-- a row replaces it.
SET @lust_gate := 'in_combat and victim and victim_max_hp >= 80000000 and not (has_aura(57724) or has_aura(57723) or has_aura(80354) or has_aura(390435) or has_aura(264689) or has_aura(95809))';

UPDATE `bot_rotation_strategies`
SET `rotation` = CONCAT('# Bloodlust / Heroism at a raid boss\n',
    'when knows(2825) and ready(2825) and ', @lust_gate, ' -> cast 2825\n',
    'when knows(32182) and ready(32182) and ', @lust_gate, ' -> cast 32182\n', `rotation`)
WHERE `name` = 'native' AND `spec_id` IN (262, 263, 264) AND `rotation` NOT LIKE '%-> cast 2825\n%';

UPDATE `bot_rotation_strategies`
SET `rotation` = CONCAT('# Time Warp at a raid boss\n',
    'when knows(80353) and ready(80353) and ', @lust_gate, ' -> cast 80353\n', `rotation`)
WHERE `name` = 'native' AND `spec_id` IN (62, 63, 64) AND `rotation` NOT LIKE '%-> cast 80353\n%';

UPDATE `bot_rotation_strategies`
SET `rotation` = CONCAT('# Fury of the Aspects at a raid boss\n',
    'when knows(390386) and ready(390386) and ', @lust_gate, ' -> cast 390386\n', `rotation`)
WHERE `name` = 'native' AND `spec_id` IN (1467, 1468, 1473) AND `rotation` NOT LIKE '%-> cast 390386\n%';
