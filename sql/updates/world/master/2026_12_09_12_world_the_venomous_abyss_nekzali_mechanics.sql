-- The Venomous Abyss, Nek'zali the Soulcoiler (DungeonEncounter 3470): Gravebound Advance absorbs 25% of the Restless
-- Amani's maximum health; a Latent Cultist rises where Essence Rend expires or is dispelled.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1287533,1287434) AND `ScriptName` IN ('spell_nekzali_gravebound_advance','spell_nekzali_essence_rend_debuff');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1287533,'spell_nekzali_gravebound_advance'),
(1287434,'spell_nekzali_essence_rend_debuff');
