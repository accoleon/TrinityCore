-- Nek'zali the Soulcoiler (DungeonEncounter 3470): a Latent Cultist's area (42390, from 1289985) draws the cultist's
-- spirit with the Latent Cultist visuals of 1287060 (SpellVisual 178932, 178958, 179349, 179343: a translucent cultist
-- model dancing with AnimKit 36412, 36411 or 36502 in a necrotic pool, fx_latentcultist_areatrigger.m2), not the
-- Soulcoil Well's pool ([DNT] Well Visual 1293547), which drew a well-sized ring round every cultist.
UPDATE `areatrigger_create_properties` SET `SpellForVisuals`=1287060 WHERE `Id`=42390 AND `IsCustom`=0;
