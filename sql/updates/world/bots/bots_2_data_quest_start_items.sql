-- Restores quest_template.StartItem where it is 0 and the reference data sets one, and gives the quest a
-- quest_template_addon ProvidedItemCount of 1 when it has none. A quest whose StartItem is already set keeps it.

UPDATE `quest_template` SET `StartItem`=60809 WHERE `ID`=27010;
UPDATE `quest_template` SET `StartItem`=79332 WHERE `ID`=30363;
UPDATE `quest_template` SET `StartItem`=9172 WHERE `ID` IN (33080, 50769, 52286, 59767);
UPDATE `quest_template` SET `RewardSpell`=0 WHERE `ID` IN (35245, 83827);
UPDATE `quest_template` SET `StartItem`=128287 WHERE `ID`=39385;
UPDATE `quest_template` SET `StartItem`=136970 WHERE `ID` IN (40727, 40730, 40745, 41878, 42486, 42488, 42489, 42722, 42792, 42829, 42832, 42833, 42841, 43317, 43318, 43352);
UPDATE `quest_template` SET `StartItem`=138111 WHERE `ID`=42738;
UPDATE `quest_template` SET `StartItem`=140378 WHERE `ID`=42802;
UPDATE `quest_template` SET `StartItem`=152727 WHERE `ID`=48823;
UPDATE `quest_template` SET `StartItem`=152894 WHERE `ID`=48895;
UPDATE `quest_template` SET `StartItem`=153355 WHERE `ID`=49239;
UPDATE `quest_template` SET `StartItem`=163196 WHERE `ID`=52208;
UPDATE `quest_template` SET `StartItem`=167547 WHERE `ID` IN (52765, 52766);
UPDATE `quest_template` SET `StartItem`=165638 WHERE `ID`=54104;
UPDATE `quest_template` SET `StartItem`=165723 WHERE `ID`=54203;
UPDATE `quest_template` SET `StartItem`=167830 WHERE `ID`=55425;
UPDATE `quest_template` SET `StartItem`=169894 WHERE `ID`=57003;
UPDATE `quest_template` SET `StartItem`=174947 WHERE `ID` IN (58962, 59970);
UPDATE `quest_template` SET `StartItem`=175409 WHERE `ID`=59210;
UPDATE `quest_template` SET `StartItem`=185742 WHERE `ID`=63615;
UPDATE `quest_template` SET `StartItem`=195220 WHERE `ID`=66040;
UPDATE `quest_template` SET `RewardItem1`=0, `RewardAmount1`=0 WHERE `ID`=70414;
UPDATE `quest_template` SET `StartItem`=203410 WHERE `ID`=72545;
UPDATE `quest_template` SET `StartItem`=203701 WHERE `ID`=74503;
UPDATE `quest_template` SET `StartItem`=208401 WHERE `ID`=76552;
UPDATE `quest_template` SET `StartItem`=225973 WHERE `ID`=83632;
UPDATE `quest_template` SET `StartItem`=228640 WHERE `ID`=84725;

DELETE FROM `quest_template_addon` WHERE `ID` IN (30363, 33080, 39385, 40727, 40730, 40745, 41878, 42486, 42488, 42489, 42722, 42738, 42792, 42802, 42829, 42832, 42833, 42841, 43317, 43318, 43352, 48823, 48895, 49239, 50769, 52208, 52286, 52765, 52766, 54104, 54203, 55425, 57003, 58962, 59210, 59767, 59970, 63615, 66040, 72545, 74503, 76169, 76552, 78656, 78747, 79206, 79526, 79554, 79555, 80378, 81621, 82478, 82956, 83632, 83827, 84725, 84904, 85186, 85428, 86903, 90718, 91835, 92326, 94831);
INSERT INTO `quest_template_addon` (`ID`, `ProvidedItemCount`) VALUES
(30363, 1),
(33080, 1),
(39385, 1),
(40727, 1),
(40730, 1),
(40745, 1),
(41878, 1),
(42486, 1),
(42488, 1),
(42489, 1),
(42722, 1),
(42738, 1),
(42792, 1),
(42802, 1),
(42829, 1),
(42832, 1),
(42833, 1),
(42841, 1),
(43317, 1),
(43318, 1),
(43352, 1),
(48823, 1),
(48895, 1),
(49239, 1),
(50769, 1),
(52208, 1),
(52286, 1),
(52765, 1),
(52766, 1),
(54104, 1),
(54203, 1),
(55425, 1),
(57003, 1),
(58962, 1),
(59210, 1),
(59767, 1),
(59970, 1),
(63615, 1),
(66040, 1),
(72545, 1),
(74503, 1),
(76169, 1),
(76552, 1),
(78656, 1),
(78747, 1),
(79206, 1),
(79526, 1),
(79554, 1),
(79555, 1),
(80378, 1),
(81621, 1),
(82478, 1),
(82956, 1),
(83632, 1),
(83827, 1),
(84725, 1),
(84904, 1),
(85186, 1),
(85428, 1),
(86903, 1),
(90718, 1),
(91835, 1),
(92326, 1),
(94831, 1);
UPDATE `quest_template_addon` SET `ProvidedItemCount`=1 WHERE `ID` IN (27010, 85075);
