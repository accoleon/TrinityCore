-- Item 769: harmful auras the bots never dispel (the dispel backfires on the dispeller or the group).
CREATE TABLE IF NOT EXISTS `bot_dispel_skip` (
  `spell_id` INT UNSIGNED NOT NULL,
  `comment` VARCHAR(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`spell_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `bot_dispel_skip` WHERE `spell_id` IN (30108,43522,65812,34914,202347,26180,264560,72368,228744,228810,228818,228794,228811,228819,70337,70338,448561,261440,260703,28169,74562,74792);
INSERT INTO `bot_dispel_skip` (`spell_id`, `comment`) VALUES
(30108,'Unstable Affliction: backfires on the dispeller'),
(43522,'Unstable Affliction (Hex Lord Malacrass): backfires on the dispeller'),
(65812,'Unstable Affliction (Faction Champions): backfires on the dispeller'),
(34914,'Vampiric Touch: backfires on the dispeller'),
(202347,'Stellar Flare: backfires on the dispeller'),
(26180,'Wyvern Sting (Princess Huhuran): 3000 damage on dispel instead of 500'),
(264560,'Choking Brine (Aqu''sirr): brine missiles only on dispel'),
(72368,'Shared Suffering (Marwyn): all remaining ticks at once on dispel'),
(228744,'Flaming Volatile Foam (Guarm): jumps to the nearest ally on dispel'),
(228810,'Briney Volatile Foam (Guarm): jumps to the nearest ally on dispel'),
(228818,'Shadowy Volatile Foam (Guarm): jumps to the nearest ally on dispel'),
(228794,'Flaming Volatile Foam (Guarm): jumps to the nearest ally on dispel'),
(228811,'Briney Volatile Foam (Guarm): jumps to the nearest ally on dispel'),
(228819,'Shadowy Volatile Foam (Guarm): jumps to the nearest ally on dispel'),
(70337,'Necrotic Plague: jumps on dispel'),
(70338,'Necrotic Plague: jumps on dispel'),
(448561,'Shadows of Doubt (Orator Krix''vizk): Doubt pools ring the target on dispel'),
(261440,'Virulent Pathogen (Waycrest): infect AoE on dispel'),
(260703,'Unstable Runic Mark (Heartsbane Triad): AoE on dispel'),
(28169,'Mutating Injection (Grobbulus): Poison Cloud on dispel'),
(74562,'Fiery Combustion (Halion): explosion at the target on dispel'),
(74792,'Soul Consumption (Halion): explosion at the target on dispel');
