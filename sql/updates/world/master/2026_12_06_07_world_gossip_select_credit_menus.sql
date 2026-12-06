-- Gossip menus whose option rows are missing: SmartAI gossip-select credit rows (event 62) name a menu and option index
-- that must exist for the option to be offered. Rows are imported from the reference world DB for the creatures it links
-- to the menu; a menu whose rows are corrupt there (negative GossipOptionID, TextID 999999999, entry-shaped menu id) is skipped.
-- A creature that already links another menu keeps it. The greeting text is 16777215 where npc_text lacks the reference TextID.


DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (19819,21356,21357,21409,24868,24880,24892,25371,28406,28437,29169,29274,30861,32171,32312,33507,90001,90002,90003,90004,131763,229177);

INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(19819, 0, 1, 21, 'Open the portal.', 108248, 0, 1, 0, 0, NULL, 0, 0, '', 0, NULL, NULL, 0),
(21356, 47773, 0, 0, '<Show him the Word of Zul.>', 134581, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50791),
(21357, 47774, 0, 0, '<Show her the Word of Zul.>', 134637, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50791),
(21357, 47775, 1, 0, 'When did you last talk to Zul?', 134588, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50791),
(21409, 48005, 0, 0, '<Show him the Word of Zul.>', 134581, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50791),
(24868, 0, 0, 0, 'I''m ready to go.', 72984, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(24880, 0, 0, 0, 'Give me my costume, please (Sargeras)', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(24880, 0, 1, 0, 'Give me my costume, please (Nathanos)', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(24880, 0, 2, 0, '<You hold still.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(24880, 0, 3, 0, 'Please remove my costume.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(24892, 0, 0, 0, 'Give me my costume, please (Reverence)', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(25371, 0, 0, 0, 'Take me to the Queen''s audience chamber, please.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 37474),
(28406, 0, 0, 0, '|cFF0000FF(Quest)|r So, about the Azure Span...', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(28406, 55708, 1, 0, 'What is this gift from Tyr?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 48999),
(28406, 0, 2, 0, '|cFF0000FF(Quest)|r All of the Oathstones have been restored.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(28406, 107526, 3, 0, '|cFF0000FF(Quest)|r I am ready.', 172085, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 47871),
(28406, 120503, 4, 0, 'What news is there of the Incarnates?', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 53441),
(28406, 109133, 6, 0, '|cFF0000FF(Quest)|r Show me.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50585),
(28437, 56392, 1, 0, 'I am unsure about the profession you suggested.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 49474),
(28437, 56393, 2, 0, '|cFF0000FF(Quest)|r I''m ready to take the professions personality quiz.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 49474),
(28437, 56395, 4, 0, 'Why did you join the Artisan''s Consortium?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 51187),
(28437, 55035, 5, 0, 'Profession Trainers', 205567, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 51187),
(28437, 55036, 6, 0, 'Profession Trainers', 205567, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 49474),
(28437, 56334, 8, 0, '|cFF0000FF(Quest)|r Give me directions to a trainer.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 49474),
(29169, 0, 1, 0, 'I understand.', 53318, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(29169, 0, 2, 0, 'The Primalists have captured Ohn''ahra and have allied with Clan Nokhud.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(29169, 108751, 3, 0, '|cFF0000FF(Quest)|r <Ask about Bovan Windtotem and his tribe.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50791),
(29274, 0, 0, 0, 'What is the charge of the green dragonflight?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(29274, 0, 1, 0, 'What is going on in the Emerald Gardens?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(29274, 0, 2, 0, 'What is the relationship between the green dragonflight and the Maruuk centaur?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(29274, 56585, 3, 0, '|cFF0000FF(Quest)|r I am here to help restore the Green Oathstone.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 46924),
(30861, 109048, 0, 0, '|cFF0000FF(Quest)|r Have you learned anything?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 50585),
(32171, 110694, 0, 0, 'I''m ready to begin the ceremony.', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 53441),
(32171, 111166, 8, 0, 'Let''s go.', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 53441),
(32312, 111188, 0, 0, 'I''m ready to leave the party.', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 53441),
(33507, 120504, 0, 0, '<Speak with Shandris and Tyrande.>', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 53441),
(90001, 0, 0, 0, 'We need to regroup, Sergeant! Go to the nearby village.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(90002, 0, 0, 0, 'Snap out of it! You''re alive! Nazgrim has ordered us to report to the nearby village.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(90003, 0, 0, 0, 'On your feet! Nazgrim is organizing a counter-attack. We''re regrouping in the village.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(90004, 0, 0, 0, 'Quit messing around and use your knife! Nazgrim wants you to report to the village immediately.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(131763, 0, 0, 0, 'I am ready', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 61609),
(229177, 0, 0, 0, 'I understand.', 307552, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 61609);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (19819,21356,21357,21409,25371,28406,28437,29169,29274,30861,32171,32312,33507,90001,90002,90003,90004,131763,229177);

INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(19819, 16777215, 0),
(21356, 32495, 0),
(21357, 16777215, 0),
(21409, 16777215, 0),
(25371, 40007, 0),
(28406, 16777215, 0),
(28437, 16777215, 0),
(29169, 29169, 0),
(29169, 16777215, 0),
(29274, 16777215, 0),
(30861, 16777215, 0),
(32171, 16777215, 0),
(32312, 16777215, 0),
(33507, 16777215, 0),
(90001, 16777215, 0),
(90002, 16777215, 0),
(90003, 16777215, 0),
(90004, 16777215, 0),
(131763, 16777215, 0),
(229177, 16777215, 0);

DELETE FROM `creature_template_gossip` WHERE (`CreatureID`, `MenuID`) IN ((55141, 90002),(55146, 90004),(55162, 90001),(55170, 90003),(107966, 19819),(125485, 21356),(125489, 21357),(126009, 21409),(131763, 131763),(158543, 25371),(181198, 29169),(187270, 229177),(187678, 28406),(192498, 28437),(194927, 29274),(200085, 30861),(206849, 32312),(208537, 32171),(216067, 33507));

INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(55141, 90002, 0),
(55146, 90004, 0),
(55162, 90001, 0),
(55170, 90003, 0),
(107966, 19819, 0),
(125485, 21356, 0),
(125489, 21357, 0),
(126009, 21409, 0),
(131763, 131763, 0),
(158543, 25371, 0),
(181198, 29169, 0),
(187270, 229177, 0),
(187678, 28406, 0),
(192498, 28437, 0),
(194927, 29274, 0),
(200085, 30861, 0),
(206849, 32312, 0),
(208537, 32171, 0),
(216067, 33507, 0);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (55141,55146,55162,55170,107966,125485,125489,126009,131763,158543,160500,161066,161106,181198,187270,187678,192498,194927,200085,206849,208537,216067);
