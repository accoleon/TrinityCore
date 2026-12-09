-- Elemental Shaman: Call of the Ancestors (Ancestors copy the shaman's spells), Fury of the Storms (Stormkeeper summons a
-- Storm Elemental), Call of Fire (Ascendance summons a Fire Elemental) and the summons' AI.
-- Devastation Evoker: Shattering Stars and Scintillation on Eternity Surge.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_sha_call_of_the_ancestors_trigger', 'spell_sha_stormkeeper_summons',
    'spell_sha_ascendance_call_of_fire', 'spell_sha_ancestral_swiftness_ancestor', 'spell_sha_ancestor_lava_burst',
    'spell_evo_shattering_star', 'spell_evo_scintillation');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(8042, 'spell_sha_call_of_the_ancestors_trigger'),
(51505, 'spell_sha_call_of_the_ancestors_trigger'),
(61882, 'spell_sha_call_of_the_ancestors_trigger'),
(114050, 'spell_sha_call_of_the_ancestors_trigger'),
(117014, 'spell_sha_call_of_the_ancestors_trigger'),
(188196, 'spell_sha_call_of_the_ancestors_trigger'),
(188389, 'spell_sha_call_of_the_ancestors_trigger'),
(188443, 'spell_sha_call_of_the_ancestors_trigger'),
(196840, 'spell_sha_call_of_the_ancestors_trigger'),
(462620, 'spell_sha_call_of_the_ancestors_trigger'),
(470057, 'spell_sha_call_of_the_ancestors_trigger'),
(191634, 'spell_sha_stormkeeper_summons'),
(114050, 'spell_sha_ascendance_call_of_fire'),
(443454, 'spell_sha_ancestral_swiftness_ancestor'),
(447419, 'spell_sha_ancestor_lava_burst'),
(1265804, 'spell_evo_shattering_star'),
(356995, 'spell_evo_scintillation');

UPDATE `creature_template` SET `ScriptName` = 'npc_sha_ancestor' WHERE `entry` = 221177;
UPDATE `creature_template` SET `ScriptName` = 'npc_sha_elemental_guardian' WHERE `entry` IN (61029, 95061, 77942, 77936);
