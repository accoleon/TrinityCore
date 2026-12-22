-- The area strike a spell's script casts round the caster, which no effect of the spell names. The bots keep such a spell off a creature under
-- the party's crowd control and off creatures nobody has pulled (`BotDungeonMgr::EnemyAreaRadius`). A row with needs_aura counts while the caster
-- has that aura and comes before one without.
CREATE TABLE IF NOT EXISTS `bot_spell_strike_area` (
  `spell_id` int unsigned NOT NULL,
  `strike_spell_id` int unsigned NOT NULL,
  `needs_aura` int unsigned NOT NULL DEFAULT 0,
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`,`needs_aura`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
DELETE FROM `bot_spell_strike_area` WHERE `spell_id` = 13877;
INSERT INTO `bot_spell_strike_area` (`spell_id`,`strike_spell_id`,`needs_aura`,`comment`) VALUES
(13877,331850,0,'Blade Flurry (spell_rog_blade_flurry_cast)'),
(13877,429951,381878,'Blade Flurry with Deft Maneuvers (spell_rog_blade_flurry_cast)');
