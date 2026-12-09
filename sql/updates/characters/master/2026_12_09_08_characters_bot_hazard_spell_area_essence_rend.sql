-- Nek'zali the Soulcoiler: a player carrying Essence Rend (1287434) leaves a Latent Cultist where it stands when the
-- damage over time ends: the 6 yd burst (1292899) and the lingering area. The bearer takes it away from the raid.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id`=1287434;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`, `trigger_kind`, `area_spell_id`, `gather_entry`, `comment`) VALUES
(1287434, 'aura', 1292899, 0, 'The Venomous Abyss, Nek''zali: Essence Rend -> Latent Cultist (1292899 and areatrigger 42081) at the bearer on expiry');
