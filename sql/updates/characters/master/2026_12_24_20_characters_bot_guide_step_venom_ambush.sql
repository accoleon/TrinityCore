-- "Prey: Venom Ambush" in the world quest guides: every zone's row names the Eversong Woods ambusher, and the Zul'Aman row
-- the Eversong Woods quest. Each row gets its own zone's quest and ambusher.
UPDATE `bot_guide_step` SET `quest_id` = 95942, `npc_id` = 263086 WHERE `guide` LIKE '%The Coiled Isle World Quests' AND `quest_id` IN (95942, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96588, `npc_id` = 265807 WHERE `guide` LIKE '%Voidstorm World Quests' AND `quest_id` IN (96588, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96589, `npc_id` = 266160 WHERE `guide` LIKE '%Harandar World Quests' AND `quest_id` IN (96589, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96590, `npc_id` = 266239 WHERE `guide` LIKE '%Zul''Aman World Quests' AND `quest_id` IN (96590, 96591) AND `npc_id` = 266444;
