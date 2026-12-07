-- Creatures named in creature_queststarter / creature_questender that lack UNIT_NPC_FLAG_QUESTGIVER (2): the core
-- refuses quest dialog with them. OR bit 2 into creature_template.npcflag and into non-NULL creature.npcflag overrides
-- of their spawns. 167126 (Shuja Grimaxe) is skipped: npc_prisoner_q55879 removes the flag at runtime.
-- UNIT_NPC_FLAG_GOSSIP (1) is added where the entry has a creature_template_gossip row and lacks it.
SET @IDS := '11178,13179,13181,13437,13438,13439,13447,15294,19169,19171,19176,19177,19227,20102,31081,35198,38895,45150,45540,49230,49231,49340,51733,79241,102278,112555,186547,187800,189973,192335,192926,193108,193835,194590,194680,194904,195454,195547,195935,196018,196544,196620,196707,221890,224807';
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE FIND_IN_SET(`entry`, @IDS);
UPDATE `creature_template` t SET t.`npcflag` = t.`npcflag` | 1
WHERE FIND_IN_SET(t.`entry`, @IDS) AND (t.`npcflag` & 1) = 0
  AND EXISTS (SELECT 1 FROM `creature_template_gossip` g WHERE g.`CreatureID` = t.`entry`);
UPDATE `creature` SET `npcflag` = `npcflag` | 2 WHERE `npcflag` IS NOT NULL AND FIND_IN_SET(`id`, @IDS);
