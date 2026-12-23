-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Soulcoil Well's area (41698, from 1284032) and a Latent Cultist's
-- area (42390, from 1289985) draw their necrotic pool with [DNT] Well Visual (1293547, SpellXSpellVisual 181590):
-- 1284032 has no visual of its own.
-- Latent Cultist (261908): a spirit at the size of the players, not three to almost four times it.
-- Essence Rend (1287427): the link's hit outcome and its end are logged.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=41698;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `SpellForVisuals`, `ShapeData0`, `ShapeData1`, `ScriptName`) VALUES
(41698, 0, 41698, 0, 1293547, 8, 8, 'at_venomous_abyss_ground');

DELETE FROM `creature_template_model` WHERE `CreatureID`=261908;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `Probability`, `VerifiedBuild`) VALUES
(261908, 0, 143242, 1, 69497),
(261908, 1, 143240, 1, 69497),
(261908, 2, 143020, 1, 69497),
(261908, 3, 143018, 1, 69497);

DELETE FROM `spell_script_names` WHERE `spell_id`=1287427;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1287427, 'spell_nekzali_essence_rend_link');
