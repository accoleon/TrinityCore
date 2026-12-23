-- "Skyriding Talents and You" (68798) has three objectives in the current client data: the talk with Lithragosa, the skill
-- track and the talk with Celormu. The dragon glyph (criteria tree 139844) and the 'Take to the Skies' skill (139846) are
-- objectives of older builds, which a player or a bot can no longer complete.
DELETE FROM `quest_objectives_locale` WHERE `ID` IN (431836, 431837);
DELETE FROM `quest_objectives` WHERE `ID` IN (431836, 431837) AND `QuestID` = 68798;
