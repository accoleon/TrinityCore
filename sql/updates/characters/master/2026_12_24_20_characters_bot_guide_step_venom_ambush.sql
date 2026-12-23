-- "Prey: Venom Ambush" in the world quest guides: every zone's row names the Eversong Woods ambusher, and the Zul'Aman row
-- the Eversong Woods quest. Each row gets its own zone's quest and ambusher.
UPDATE `bot_guide_step` SET `quest_id` = 95942, `npc_id` = 263086 WHERE `guide` LIKE '%The Coiled Isle World Quests' AND `quest_id` IN (95942, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96588, `npc_id` = 265807 WHERE `guide` LIKE '%Voidstorm World Quests' AND `quest_id` IN (96588, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96589, `npc_id` = 266160 WHERE `guide` LIKE '%Harandar World Quests' AND `quest_id` IN (96589, 96591) AND `npc_id` = 266444;
UPDATE `bot_guide_step` SET `quest_id` = 96590, `npc_id` = 266239 WHERE `guide` LIKE '%Zul''Aman World Quests' AND `quest_id` IN (96590, 96591) AND `npc_id` = 266444;

-- The Zul'Aman row is done by its own quest's objective.
DELETE FROM `bot_condition` WHERE `owner` = 'guide' AND `cond_id` = 328591926;
INSERT INTO `bot_condition` (`owner`, `cond_id`, `alt`, `kind`, `arg1`, `arg2`, `arg3`, `op`, `negate`, `raw`)
VALUES ('guide', 328591926, 0, 'objective_remaining', 96590, 2, 0, '==', 0, NULL);
UPDATE `bot_guide_step` SET `complete_cond` = 328591926 WHERE `quest_id` = 96590 AND `complete_cond` = 328591925;
