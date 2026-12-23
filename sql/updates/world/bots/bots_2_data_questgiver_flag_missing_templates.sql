-- Creatures named in creature_queststarter / creature_questender that lack UNIT_NPC_FLAG_QUESTGIVER (2): the core
-- refuses quest dialog with them. OR bit 2 into creature_template.npcflag and into non-NULL creature.npcflag overrides
-- of their spawns. 167126 (Shuja Grimaxe) is skipped: npc_prisoner_q55879 removes the flag at runtime.
-- UNIT_NPC_FLAG_GOSSIP (1) is added where the entry has a creature_template_gossip row and lacks it.

DELETE FROM `creature` WHERE `guid` IN (99275101, 99275104);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`) VALUES
(99275101, 221890, 2739, 0, 1431.89, 453.802, 59.7, 4.7, 3),
(99275104, 224807, 1, 1637, 1554.25, -4215.67, 54.1, 4.7, 2);

UPDATE `creature_template` SET `npcflag`=18 WHERE `entry` IN (11178, 45540);
UPDATE `creature_template` SET `npcflag`=3 WHERE `entry` IN (13179, 13437, 13438, 13439, 13447, 19169, 19171, 19176, 19177, 20102, 31081, 38895, 45150, 49230, 49231, 51733, 102278);
UPDATE `creature_template` SET `npcflag`=3, `unit_flags`=832 WHERE `entry`=13181;
UPDATE `creature_template` SET `npcflag`=2 WHERE `entry`=15294;
UPDATE `creature_template` SET `npcflag`=131 WHERE `entry`=19227;
UPDATE `creature_template` SET `npcflag`=3, `unit_flags2`=0 WHERE `entry`=35198;
UPDATE `creature_template` SET `npcflag`=2, `unit_flags`=768 WHERE `entry`=49340;
UPDATE `creature_template` SET `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=112555;
UPDATE `creature_template` SET `faction`=3273, `npcflag`=130, `AIName`='SmartAI' WHERE `entry` IN (186547, 196544);
UPDATE `creature_template` SET `faction`=35, `npcflag`=2 WHERE `entry` IN (187800, 189973, 192926, 193108, 193835, 194590, 194680, 194904, 195454, 224807);
UPDATE `creature_template` SET `faction`=2006, `npcflag`=2 WHERE `entry`=192335;
UPDATE `creature_template` SET `faction`=35, `npcflag`=130 WHERE `entry`=195547;
UPDATE `creature_template` SET `faction`=35, `npcflag`=2, `AIName`='SmartAI' WHERE `entry` IN (195935, 221890);
UPDATE `creature_template` SET `faction`=3273, `npcflag`=2, `AIName`='SmartAI' WHERE `entry`=196620;
UPDATE `creature_template` SET `faction`=3166, `npcflag`=130 WHERE `entry`=196707;
