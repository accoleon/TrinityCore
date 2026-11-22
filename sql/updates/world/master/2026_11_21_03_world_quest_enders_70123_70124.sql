-- Quests 70123 "Primal Pests" and 70124 "Practice Materials": enders Scalecommander Azurathel (187252) and Thaelin Darkanvil (189021), already spawned at Wingrest Embassy.
-- Evidence: quest_poi ObjectiveIndex -1 at (3542,-1469) / (3546,-1446); LoreWalker creature_questender (187252,70123),(189021,70124); 187252 needs npcflag QUESTGIVER (2).
DELETE FROM `creature_questender` WHERE (`id` = 187252 AND `quest` = 70123) OR (`id` = 189021 AND `quest` = 70124);
INSERT INTO `creature_questender` (`id`,`quest`) VALUES (187252,70123),(189021,70124);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 187252;
