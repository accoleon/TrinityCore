-- Elemental Shaman: Earthquake Overload (its area trigger is Earthquake's), Earth Shock Overload, Lightning Capacitor, the
-- Overloads of the Lava Bursts Purging Flames and Ascendance fire, the Ancestor's Chain Lightning.
DELETE FROM `areatrigger_create_properties` WHERE `Id` = 16949 AND `IsCustom` = 0;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `AnimId`, `TimeToTargetScale`, `Speed`, `Shape`,
    `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`, `VerifiedBuild`) VALUES
(16949, 0, 8382, 0, 0, -1, 6000, 1, 4, 8, 8, 7, 7, 3, 3, 'areatrigger_sha_earthquake', 0);

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_lightning_capacitor', 'spell_sha_lightning_shield_capacitor')
    OR (`spell_id` = 462620 AND `ScriptName` = 'spell_sha_earthquake')
    OR (`spell_id` = 298765 AND `ScriptName` IN ('spell_sha_earthquake_tick', 'spell_sha_inferno_arc', 'spell_sha_mastery_elemental_overload_proc'))
    OR (`spell_id` = 285466 AND `ScriptName` = 'spell_sha_ascendance_lava_burst_damage')
    OR `ScriptName` = 'spell_sha_ancestor_chain_lightning'
    OR (`spell_id` = 381725 AND `ScriptName` = 'spell_sha_mastery_elemental_overload_proc');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(462862, 'spell_sha_lightning_capacitor'),
(192106, 'spell_sha_lightning_shield_capacitor'),
(462620, 'spell_sha_earthquake'),
(298765, 'spell_sha_earthquake_tick'),
(298765, 'spell_sha_inferno_arc'),
(298765, 'spell_sha_mastery_elemental_overload_proc'),
(285466, 'spell_sha_ascendance_lava_burst_damage'),
(447425, 'spell_sha_ancestor_chain_lightning'),
(381725, 'spell_sha_mastery_elemental_overload_proc');
