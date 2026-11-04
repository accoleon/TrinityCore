-- Duskhaven quest pairs a player does both of were one-of-a-group (positive ExclusiveGroup), so the
-- second of each pair was refused once the first was taken:
--   14347 "Hold the Line" / 14348 "You Can't Take 'Em Alone" (both before 14366 "Holding Steady"),
--   14400 "I Can't Wear This" / 14406 "The Crowley Orchard",
--   14401 "Grandma's Cat" / 14404 "Not Quite Shipshape" / 14416 "The Hungry Ettin".
-- LoA-Pandaria v1.0.4 quest_template_addon has ExclusiveGroup 0 for all of them (14404: -14404, a group
-- of one). With 0 each still unlocks its NextQuestID on its own (Player::SatisfyQuestDependentPreviousQuests).
-- 14402/14405/14463 (group 14402, one of them before 14465) stay as they are: the guide takes 14405 only.
UPDATE `quest_template_addon` SET `ExclusiveGroup`=0 WHERE `ID` IN (14347,14348,14400,14406,14401,14404,14416);
