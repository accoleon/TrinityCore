-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Soulcoil Well's area (41698, from 1284032) and a Latent Cultist's
-- area (42390, from 1289985) draw their necrotic pool with [DNT] Well Visual (1293547, SpellXSpellVisual 181590):
-- 1284032 has no visual of its own.
UPDATE `areatrigger_create_properties` SET `SpellForVisuals`=1293547 WHERE `Id` IN (41698, 42390) AND `IsCustom`=0;

-- Latent Cultist (261908): a spirit at the size of the players, not three to almost four times it.
UPDATE `creature_template_model` SET `DisplayScale`=1 WHERE `CreatureID`=261908;

-- Essence Rend (1287427): the link's hit outcome and its end are logged.
DELETE FROM `spell_script_names` WHERE `spell_id`=1287427 AND `ScriptName`='spell_nekzali_essence_rend_link';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1287427,'spell_nekzali_essence_rend_link');
