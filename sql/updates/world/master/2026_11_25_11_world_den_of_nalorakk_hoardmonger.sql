-- Item 1219: The Hoardmonger (241812, Den of Nalorakk) Normal abilities.
-- Spell scripts (boss_the_hoardmonger.cpp)
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1234233, 1245593, 1235129);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1234233, 'spell_hoardmonger_spoiled_supplies'),
(1245593, 'spell_hoardmonger_putrid_burst'),
(1235129, 'spell_hoardmonger_bonespike_slam');

-- Areatriggers. The spell effect (SPELL_EFFECT_CREATE_AREATRIGGER, MiscValue 37715 / 37759) looks the create properties up
-- with IsCustom = 0, so both rows are IsCustom 0 (ids that no client AreaTrigger or upstream row uses).
-- 37715 Rotten Mushroom (spell 1234740, 12 s): sphere radius 2 yd, a step on it gives Toxic Spores and destroys it.
-- 37759 Bonespike (spell 1235192, 45 s): cylinder of radius 1 yd (6 yd high, from 3 yd below), applies Bonespiked on enter. A cylinder
-- holds a player's own position, a sphere also the player's combat reach: in the logs 92 percent of the stays end within half a second at half speed.
DELETE FROM `areatrigger_template` WHERE `Id` IN (37715, 37759) AND `IsCustom` = 0;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `VerifiedBuild`) VALUES
(37715, 0, 0, 0),
(37759, 0, 0, 0);

DELETE FROM `areatrigger_create_properties` WHERE `Id` IN (37715, 37759) AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(37715, 0, 37715, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 0, 2,   2,   0, 0, 0, 0, 0, 0, 'at_hoardmonger_rotten_mushroom', 0),
(37759, 0, 37759, 0, 0, 0, 0, 0, 0, -1, 0, 0, NULL, 0, 4, 1,   1,   6, 6, -3, -3, 0, 0, 'at_hoardmonger_bonespike', 0);

-- The summoned Path Helper (257117) and Rotten Mushroom (244584) carry ContentTuningID 0 (level 1): give them the boss's tuning.
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3906 WHERE `Entry` IN (244584, 257117) AND `DifficultyID` = 0;
