-- "Skyriding Talents and You" (68798) has three objectives in the current client data: the talk with Lithragosa, the skill
-- track and the talk with Celormu. The dragon glyph (criteria tree 139844) and the 'Take to the Skies' skill (139846) are
-- objectives of older builds, which a player or a bot can no longer complete.

DELETE FROM `quest_objectives` WHERE `ID` IN (431836, 431837);

DELETE FROM `quest_objectives_locale` WHERE (`ID`, `locale`) IN ((431836, 'deDE'), (431836, 'esES'), (431836, 'esMX'), (431836, 'frFR'), (431836, 'itIT'), (431836, 'koKR'), (431836, 'ptBR'), (431836, 'ruRU'), (431836, 'zhCN'), (431836, 'zhTW'), (431837, 'deDE'), (431837, 'esES'), (431837, 'esMX'), (431837, 'frFR'), (431837, 'itIT'), (431837, 'koKR'), (431837, 'ptBR'), (431837, 'ruRU'), (431837, 'zhCN'), (431837, 'zhTW'));
