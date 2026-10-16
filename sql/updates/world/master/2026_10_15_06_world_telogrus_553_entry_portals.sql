-- Item 553 (Telogrus Rift QA fixes 2,10,11,12,13). Never edit the applied 2026_10_14_05 migration; this one overrides.
-- Fix 2: arrive EAST of Umbric facing west.
UPDATE `lfg_dungeon_template` SET `position_x` = 1381.51, `position_y` = 2873.42, `position_z` = 57.8009, `orientation` = 2.25221 WHERE `dungeonId` = 1616;

-- Fix 11: the void portals are the creature 127018 'Void Rift' (spellclick, copies the flags of the 'Rift to Telogrus' 130877 that already works).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216, `unit_flags` = 768, `unit_flags2` = 67110912, `unit_flags3` = 16777216 WHERE `entry` = 127018;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 127018;
-- fix 12: the clicker casts the instant dummy 259544 'Teleport In Arrival' (cast_flags 3 = caster clicker, target clicker); the creature AI (npc_telogrus_void_rift::OnSpellClick)
-- then makes the clicker cast 'Teleport' (1325707, 1.5 s cast bar, hotfixes migration 2026_10_15_01): the client draws no bar for the spell the spellclick itself casts
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES (127018, 259544, 3, 0);
UPDATE `creature_template` SET `ScriptName` = 'npc_telogrus_void_rift' WHERE `entry` = 127018;
DELETE FROM `spell_script_names` WHERE `spell_id` = 1325707;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (1325707, 'spell_telogrus_teleport');

-- Fix 10: Durzaan speaks in stage 3 as a hidden speaker: idx 2 is a talking-head actor (CreatureId + display 79003 of Durzaan, so the client knows the sex for the text and draws the head), no 126470 spawn. When the boss exists the
-- conversation script overrides idx 2 with his guid (conversation_telogrus::OnCreate).
DELETE FROM `conversation_actors` WHERE `ConversationId` BETWEEN 905293 AND 905301 AND `Idx` = 2;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `ConversationActorGuid`, `Idx`, `CreatureId`, `CreatureDisplayInfoId`, `NoActorObject`, `ActivePlayerObject`, `VerifiedBuild`) VALUES
(905293, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905294, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905295, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905296, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905297, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905298, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905299, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905300, 905292, 0, 2, 126470, 79003, 0, 0, 0),
(905301, 905292, 0, 2, 126470, 79003, 0, 0, 0);
