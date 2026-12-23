-- Elemental Shaman: Earthquake Overload (its area trigger is Earthquake's), Earth Shock Overload, Lightning Capacitor, the
-- Overloads of the Lava Bursts Purging Flames and Ascendance fire, the Ancestor's Chain Lightning.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=16949;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `TimeToTargetScale`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ScriptName`) VALUES
(16949, 0, 8382, 0, 6000, 4, 8, 8, 7, 7, 3, 3, 'areatrigger_sha_earthquake');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (298765, 381725, 447425, 462862);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((192106, 'spell_sha_lightning_shield_capacitor'), (285466, 'spell_sha_ascendance_lava_burst_damage'), (462620, 'spell_sha_earthquake'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(192106, 'spell_sha_lightning_shield_capacitor'),
(285466, 'spell_sha_ascendance_lava_burst_damage'),
(298765, 'spell_sha_earthquake_tick'),
(298765, 'spell_sha_inferno_arc'),
(298765, 'spell_sha_mastery_elemental_overload_proc'),
(381725, 'spell_sha_mastery_elemental_overload_proc'),
(447425, 'spell_sha_ancestor_chain_lightning'),
(462620, 'spell_sha_earthquake'),
(462862, 'spell_sha_lightning_capacitor');
