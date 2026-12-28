-- Ohn'ahran Plains, Shikaar Giver 70730 (Windsage Dawa 190192): "Yak Milk Pudding purchased" (credit 196914) is given by the
-- client's spell 389383 to a player who carries the pudding 199919 beside Hearthkeeper Erden 194928, its vendor. Her SmartAI
-- row 8 (bots_2_data_dragon_isles_khaz_algar_smart_scripts.sql) has the players near her cast it; these conditions let only a
-- player who bought the pudding and whose objective is open cast it.
-- Estimate: the trigger (no sniff); the quest's own pudding objective 431216 counts only after the later objectives.

DELETE FROM `quest_template_addon` WHERE `ID`=70730 AND `ScriptName`='quest_shikaar_giver';

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=17 AND `SourceEntry`=389383;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(17, 0, 389383, 0, 0, 2, 0, 199919, 1, 0, '', 'Yak Milk Pudding purchased - the caster carries the pudding'),
(17, 0, 389383, 0, 0, 48, 0, 431352, 0, 0, '', 'Yak Milk Pudding purchased - objective 431352 of 70730 is open');
