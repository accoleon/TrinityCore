-- 14406 "The Crowley Orchard" (Gilneas / Duskhaven) was chained behind 14399 "Grandma's Lost It Alright"
-- and ahead of 14401 "Grandma's Cat". Retail (warcraft.wiki.gg/wiki/The_Crowley_Orchard): after 14397
-- "Evacuation" three chains run in parallel - Gramma (14398 -> 14399 -> 14400 -> 14401), Hayward
-- (14403 -> 14404/14412) and Crowley (14406 -> 14416 "The Hungry Ettin"); all lead to 14465
-- "To Greymane Manor". The Worgen Starter guide agrees: step 77 accepts 14397; step 78 turns in 14397
-- and accepts 14398, 14403, 14406; step 79 turns in 14406 and accepts 14416; step 84 accepts 14399.
-- With PrevQuestID 14399 a bot at step 78 was refused 14406 (prereq_missing) and stopped.

UPDATE `quest_template_addon` SET `PrevQuestID`=14397, `NextQuestID`=14416, `ExclusiveGroup`=0 WHERE `ID`=14406;
