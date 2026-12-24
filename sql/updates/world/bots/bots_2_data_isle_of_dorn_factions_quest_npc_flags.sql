-- Quest creatures of the Isle of Dorn and the Ringing Deeps (quests 78900, 79725, 79727, 82681, 82682, 83087) take their
-- LoreWalker factions; with the friendly placeholder 35 nobody can attack them.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (220246, 220249, 220252, 220308, 222946, 225900, 225901, 225904, 225905, 225906, 227388);
UPDATE `creature_template` SET `faction` = 190 WHERE `entry` IN (214162, 225889);

-- Spawned creatures that start or end a quest without the quest giver flag: the core refuses to open the quest on them.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (
    204693, 212797, 230151, 235650, 235660, 240837, 243759, 245348, 246525, 247252, 249130, 249917, 254515,
    254971, 256203, 256212, 257797);

-- Midnight talk: gossip and SmartAI of the NPCs above (gen_quest_talk_credits.py).
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (247252);
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (247252);
