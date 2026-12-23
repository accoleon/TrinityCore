-- Nek'zali the Soulcoiler (DungeonEncounter 3470): a Latent Cultist's area (42390, from 1289985) draws the cultist's
-- spirit with the Latent Cultist visuals of 1287060 (SpellVisual 178932, 178958, 179349, 179343: a translucent cultist
-- model dancing with AnimKit 36412, 36411 or 36502 in a necrotic pool, fx_latentcultist_areatrigger.m2), not the
-- Soulcoil Well's pool ([DNT] Well Visual 1293547), which drew a well-sized ring round every cultist.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=42390;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `SpellForVisuals`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(42390, 0, 42390, 0, 1287060, 6, 6, 'at_venomous_abyss_ground');
