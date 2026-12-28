-- Ohn'ahran Plains, Shikaar Giver 70730 (Windsage Dawa 190192): "Yak Milk Pudding purchased" (credit 196914) is given by the
-- client's spell 389383 when the pudding 199919 bought from Hearthkeeper Erden 194928 enters the quest's progress
-- (quest_shikaar_giver).

DELETE FROM `quest_template_addon` WHERE `ID`=70730;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(70730, 'quest_shikaar_giver');
