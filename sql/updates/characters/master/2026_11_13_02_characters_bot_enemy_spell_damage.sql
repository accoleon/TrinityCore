-- Item 995: the learned enemy spell damage a healer bot's predicted-cast term reads.
-- One row per (creature entry, spell, map difficulty): the moving average of a direct spell hit on a
-- player after armor/resist and before absorbs, and the hits seen. Written by BotHealPredict
-- (periodically and at shutdown), read at boot.
CREATE TABLE IF NOT EXISTS `bot_enemy_spell_damage` (
  `entry` int unsigned NOT NULL,
  `spell_id` int unsigned NOT NULL,
  `difficulty` tinyint unsigned NOT NULL,
  `avg_damage` double NOT NULL DEFAULT 0,
  `hits` int unsigned NOT NULL DEFAULT 0,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`entry`, `spell_id`, `difficulty`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
