-- corrections to 2026_10_31_01_world_mardum_stefalwow_port, from the slice's first boot with it (DBErrors).
-- The 10 tracked Fel Spreaders (39279): their spawn_tracking_template rows (sniffed) carry PhaseUseFlags 1, so the
-- spawns take the same phase info or the core drops them from the spawn tracking.
-- Conversation 735 actor 0: stefalwow's sniff comment names Jace Darkweaver (93759); the row had neither a guid nor a creature id.
-- Devastator missiles / Caged Soul accessories have no spellclick data on this tip; not ported.
-- Loot of the 40077 demons: their LootID was not ported, so the rows are unreferenced.
-- Generic bunnies used outside Mardum: keep their pre-port flags and auras.
-- unit_flags3 values this core rejects ("disallowed unit_flags3"): keep the pre-port values.
-- Spirit Healer
-- Caged Soul
-- Legion Devastator
-- Demon Ward
-- Colossal Infernal
-- Jace Darkweaver
-- Ashtongue Stalker
-- Coilskar Sea-Caller
-- Shivarra Destroyer
-- Fel Spreader
-- Soul Harvester
-- Spire of Woe
-- Fel Cannon
-- Fiendish Creeper
-- Ashtongue Mystic
-- Fel Axe
-- The Fel Hammer
-- Fel Visage
-- Lesser Imp
-- Shadow Portal
-- Fel Geyser
-- Questioner Arev'naal

DELETE FROM `conversation_actors` WHERE `ConversationId`=735;
INSERT INTO `conversation_actors` (`ConversationId`, `ConversationActorId`, `Idx`, `CreatureId`, `VerifiedBuild`) VALUES
(735, 50100, 0, 93759, 70575);

DELETE FROM `creature` WHERE `guid` IN (70708400, 70708401, 70708402, 70708403, 70708404, 70708405, 70708406, 70708407, 70708408, 70708409);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `phaseUseFlags`, `position_x`, `position_y`, `position_z`, `orientation`, `VerifiedBuild`) VALUES
(70708400, 97142, 1481, 7705, 7740, 1, 797.722, 2790.53, -33.0244, 0, 70575),
(70708401, 97142, 1481, 7705, 7740, 1, 812.545, 2558.1, -50.1878, 0, 70575),
(70708402, 97142, 1481, 7705, 7740, 1, 724.882, 2508.57, -66.7698, 0.990419, 70575),
(70708403, 97142, 1481, 7705, 7740, 1, 953.639, 2593.05, -58.7455, 3.59877, 70575),
(70708404, 97142, 1481, 7705, 7742, 1, 1346.19, 2598.64, 19.3268, 5.9, 70575),
(70708405, 97142, 1481, 7705, 7742, 1, 1342.95, 2381.25, 37.4402, 3.31837, 70575),
(70708406, 97142, 1481, 7705, 7741, 1, 859.047, 2903.33, -24.5017, 0, 70575),
(70708407, 97142, 1481, 7705, 7742, 1, 1478.26, 2533.52, 42.7969, 0.651824, 70575),
(70708408, 97142, 1481, 7705, 7742, 1, 1462.49, 2657.95, 35.2279, 3.31837, 70575),
(70708409, 97142, 1481, 7705, 7742, 1, 1423.96, 2338.41, 66.9208, 3.31837, 70575);

UPDATE `creature_template` SET `VerifiedBuild`=70575 WHERE `entry` IN (65183, 97624, 105316);
UPDATE `creature_template` SET `unit_flags3`=0, `VerifiedBuild`=70575 WHERE `entry`=93280;
UPDATE `creature_template` SET `unit_flags2`=67176448, `VerifiedBuild`=70575 WHERE `entry` IN (93762, 96731, 96732);
UPDATE `creature_template` SET `unit_flags2`=2048, `VerifiedBuild`=70575 WHERE `entry`=95049;
UPDATE `creature_template` SET `unit_flags2`=2048, `unit_flags3`=0, `VerifiedBuild`=70575 WHERE `entry` IN (96159, 100510, 101748);
UPDATE `creature_template` SET `unit_flags`=0, `unit_flags2`=2048, `AIName`='SmartAI', `VerifiedBuild`=70575 WHERE `entry` IN (96499, 96877);
UPDATE `creature_template` SET `BaseAttackTime`=2000, `unit_flags2`=2048, `ScriptName`='npc_coilskar_sea_caller', `VerifiedBuild`=70575 WHERE `entry`=96884;
UPDATE `creature_template` SET `BaseAttackTime`=2000, `unit_flags2`=2048, `AIName`='SmartAI', `VerifiedBuild`=70575 WHERE `entry`=96888;
UPDATE `creature_template` SET `unit_flags2`=2048, `unit_flags3`=16777216, `ScriptName`='npc_fel_spreader', `VerifiedBuild`=70575 WHERE `entry`=97142;
UPDATE `creature_template` SET `npcflag`=0, `unit_flags2`=67110912, `unit_flags3`=0, `VerifiedBuild`=70575 WHERE `entry`=97382;
UPDATE `creature_template` SET `faction`=14, `speed_walk`=2, `speed_run`=0.714286, `BaseAttackTime`=2000, `unit_flags`=33554432, `unit_flags2`=2048, `VerifiedBuild`=70575 WHERE `entry`=99003;
UPDATE `creature_template` SET `unit_flags2`=2048, `AIName`='SmartAI', `VerifiedBuild`=70575 WHERE `entry`=99759;
UPDATE `creature_template` SET `AIName`='', `ScriptName`='npc_ashtongue_mystic', `VerifiedBuild`=70575 WHERE `entry`=99914;
UPDATE `creature_template` SET `unit_flags3`=17301504, `VerifiedBuild`=70575 WHERE `entry`=100062;
UPDATE `creature_template` SET `unit_flags2`=67110912, `ScriptName`='npc_legion_devastator' WHERE `entry`=100161;
UPDATE `creature_template` SET `faction`=2189, `speed_walk`=2, `speed_run`=0.714286, `BaseAttackTime`=2000, `unit_flags`=33554432, `unit_flags2`=2048, `VerifiedBuild`=70575 WHERE `entry`=100745;
UPDATE `creature_template` SET `faction`=14, `speed_run`=1.42857, `BaseAttackTime`=1500, `unit_flags2`=2048, `VerifiedBuild`=70575 WHERE `entry`=100992;
UPDATE `creature_template` SET `faction`=1786, `BaseAttackTime`=2000, `unit_flags2`=2048, `VerifiedBuild`=70575 WHERE `entry`=101603;
UPDATE `creature_template` SET `faction`=2028, `npcflag`=16777216, `speed_run`=1.42857, `BaseAttackTime`=1500, `unit_flags2`=67110912, `VerifiedBuild`=70575 WHERE `entry`=101696;
