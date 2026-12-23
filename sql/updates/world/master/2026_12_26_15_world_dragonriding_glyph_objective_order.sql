-- "Skyriding Talents and You" (68798): the glyph is the third objective, after the talk about the skill track - the order both
-- guide addons index the client's quest log by. With order 0 it is the second, and what is indexed after it is off by one.
UPDATE `quest_objectives` SET `Order` = 1 WHERE `ID` = 431836 AND `QuestID` = 68798;
