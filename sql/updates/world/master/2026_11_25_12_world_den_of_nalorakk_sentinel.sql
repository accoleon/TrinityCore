-- Sentinel of Winter (244100) Normal abilities: spell scripts, the adds' scripts, and the areatriggers the spells create.
-- Spell effect 179 (CREATE_AREATRIGGER) looks its areatrigger up as (EffectMiscValue, IsCustom = 0), so the rows are
-- IsCustom = 0 with the ids the DB2 spells name; no DB2 AreaTrigger row exists for them, so the template rows are ours.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (1235548,1235623,1235783);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1235548, 'spell_sentinel_glacial_torment'),
(1235623, 'spell_sentinel_raging_squall'),
(1235783, 'spell_sentinel_shattering_frostspike');

-- Raging Squall (244696, summoned by 1235635) and Fractured Shivercore (244759, summoned by 1235795).
-- 244696's two sniffed models are invisible stalkers; 250992 is the visible Raging Squall model (display 109236).
UPDATE `creature_template` SET `ScriptName`='npc_sentinel_raging_squall', `faction`=16 WHERE `entry`=244696;
UPDATE `creature_template` SET `ScriptName`='npc_sentinel_fractured_shivercore', `faction`=16 WHERE `entry`=244759;
DELETE FROM `creature_template_model` WHERE `CreatureID`=244696;
INSERT INTO `creature_template_model` (`CreatureID`,`Idx`,`CreatureDisplayID`,`DisplayScale`,`Probability`,`VerifiedBuild`) VALUES
(244696,0,109236,1,1,0);

-- Areatriggers. Shapes are sphere radii (ShapeData0 = radius):
--   37676 Snowdrift: a pile of snow, 5 yd.
--   37817 / 40573 Frozen Tempest eye (37817 on the other difficulties, 40573 the Normal override): 10 yd around the boss.
--   43142 Frozen Tempest storm: 40 yd, covers the arena and pushes every player in it.
DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id` IN (37676,37817,40573,43142);
DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id` IN (37676,37817,40573,43142);
INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES
(37676,0,0,0),(37817,0,0,0),(40573,0,0,0),(43142,0,0,0);
INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`MoveCurveId`,`ScaleCurveId`,`MorphCurveId`,`FacingCurveId`,`AnimId`,`AnimKitId`,`DecalPropertiesId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ShapeData2`,`ShapeData3`,`ShapeData4`,`ShapeData5`,`ShapeData6`,`ShapeData7`,`ScriptName`,`VerifiedBuild`) VALUES
(37676,0,37676,0,0,0,0,0,0,-1,0,0,NULL,0,0,5,5,0,0,0,0,0,0,'at_sentinel_snowdrift',0),
(37817,0,37817,0,0,0,0,0,0,-1,0,0,NULL,0,0,10,10,0,0,0,0,0,0,'at_sentinel_tempest_eye',0),
(40573,0,40573,0,0,0,0,0,0,-1,0,0,NULL,0,0,10,10,0,0,0,0,0,0,'at_sentinel_tempest_eye',0),
(43142,0,43142,0,0,0,0,0,0,-1,0,0,NULL,0,0,40,40,0,0,0,0,0,0,'at_sentinel_tempest_storm',0);
