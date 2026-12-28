-- Ohn'ahran Plains, Honoring Our Ancestors 66019 (Qariin Dotur 186941): each spice picked up gives the extra action button that
-- applies it to the Raw Game Meat 377284, and the Spiced Game Meat gives the button that roasts it.
-- quest_honoring_our_ancestors gives the client's own button auras (375681 Jar, 375766 Basket, 375774 Cauldron, 375933 Roasting)
-- when the object's objective is credited and takes them back when the button's credit lands. The buttons' spells credit
-- 191359, 191360, 191361 and 191453 (SpellEffect); the three spices are thrown at the meat, the target of their
-- TARGET_DEST_NEARBY_ENTRY.
-- Estimate: that the pick-up gives the button (no sniff; RestedXP and Zygor name the button after each pick-up).

DELETE FROM `quest_template_addon` WHERE `ID`=66019;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(66019, 'quest_honoring_our_ancestors');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (375680, 375765, 375771);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 375680, 0, 0, 31, 0, 5, 377284, 0, '', 'Apply Jar of Spices - thrown at the Raw Game Meat'),
(13, 1, 375765, 0, 0, 31, 0, 5, 377284, 0, '', 'Apply Basket of Spices - thrown at the Raw Game Meat'),
(13, 1, 375771, 0, 0, 31, 0, 5, 377284, 0, '', 'Apply Cauldron of Spices - thrown at the Raw Game Meat');
