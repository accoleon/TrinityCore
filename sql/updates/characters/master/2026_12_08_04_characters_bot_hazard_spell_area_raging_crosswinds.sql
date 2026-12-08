-- bot_hazard_spell_area aura rows for Sszorak's (257347) Raging Crosswinds: the 8 s auras 1285425 and 1285453 on several
-- players end in Raging Crosswinds 1285616 around each bearer, so a bearer carries its area out of the raid.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` IN (1285425, 1285453);
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `comment`) VALUES
(1285425, 'aura', 1285616, 0, 'The Venomous Abyss, Sszorak: Raging Crosswinds -> 1285616 around the bearer on expiry'),
(1285453, 'aura', 1285616, 0, 'The Venomous Abyss, Sszorak: Raging Crosswinds (pair) -> 1285616 around the bearer on expiry');
