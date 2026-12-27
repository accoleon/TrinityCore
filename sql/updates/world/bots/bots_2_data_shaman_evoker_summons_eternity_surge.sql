-- Elemental Shaman: Call of the Ancestors (Ancestors copy the shaman's spells), Fury of the Storms (Stormkeeper summons a
-- Storm Elemental), Call of Fire (Ascendance summons a Fire Elemental), the summons' AI and critical strike damage.
-- Devastation Evoker: Shattering Stars and Scintillation on Eternity Surge.

UPDATE `creature_template` SET `ScriptName`='npc_sha_elemental_guardian' WHERE `entry` IN (61029, 77936);
UPDATE `creature_template` SET `ScriptName`='npc_sha_earth_elemental' WHERE `entry` IN (61056, 95072);
UPDATE `creature_template` SET `AIName`='SmartAI', `ScriptName`='npc_sha_elemental_guardian' WHERE `entry`=77942;
UPDATE `creature_template` SET `faction`=1629, `AIName`='SmartAI', `ScriptName`='npc_sha_elemental_guardian' WHERE `entry`=95061;
UPDATE `creature_template` SET `faction`=35, `ScriptName`='npc_sha_ancestor' WHERE `entry`=221177;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (188389, 196840, 447419, 1265804);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((8042, 'spell_sha_call_of_the_ancestors_trigger'), (51505, 'spell_sha_call_of_the_ancestors_trigger'), (61882, 'spell_sha_call_of_the_ancestors_trigger'), (114050, 'spell_sha_ascendance_call_of_fire'), (114050, 'spell_sha_call_of_the_ancestors_trigger'), (117014, 'spell_sha_call_of_the_ancestors_trigger'), (188196, 'spell_sha_call_of_the_ancestors_trigger'), (188443, 'spell_sha_call_of_the_ancestors_trigger'), (191634, 'spell_sha_stormkeeper_summons'), (356995, 'spell_evo_scintillation'), (443454, 'spell_sha_ancestral_swiftness_ancestor'), (462620, 'spell_sha_call_of_the_ancestors_trigger'), (470057, 'spell_sha_call_of_the_ancestors_trigger'));
DELETE FROM `spell_script_names` WHERE `spell_id` IN (57984, 117588, 118297, 157331, 157348, 269005) AND `ScriptName`='spell_sha_elemental_critical_damage';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8042, 'spell_sha_call_of_the_ancestors_trigger'),
(51505, 'spell_sha_call_of_the_ancestors_trigger'),
(61882, 'spell_sha_call_of_the_ancestors_trigger'),
(114050, 'spell_sha_ascendance_call_of_fire'),
(114050, 'spell_sha_call_of_the_ancestors_trigger'),
(117014, 'spell_sha_call_of_the_ancestors_trigger'),
(188196, 'spell_sha_call_of_the_ancestors_trigger'),
(57984, 'spell_sha_elemental_critical_damage'),
(117588, 'spell_sha_elemental_critical_damage'),
(118297, 'spell_sha_elemental_critical_damage'),
(157331, 'spell_sha_elemental_critical_damage'),
(157348, 'spell_sha_elemental_critical_damage'),
(269005, 'spell_sha_elemental_critical_damage'),
(188389, 'spell_sha_call_of_the_ancestors_trigger'),
(188389, 'spell_sha_flame_shock_energize'),
(188443, 'spell_sha_call_of_the_ancestors_trigger'),
(191634, 'spell_sha_stormkeeper_summons'),
(196840, 'spell_sha_call_of_the_ancestors_trigger'),
(356995, 'spell_evo_scintillation'),
(443454, 'spell_sha_ancestral_swiftness_ancestor'),
(447419, 'spell_sha_ancestor_lava_burst'),
(462620, 'spell_sha_call_of_the_ancestors_trigger'),
(470057, 'spell_sha_call_of_the_ancestors_trigger'),
(1265804, 'spell_evo_shattering_star');
