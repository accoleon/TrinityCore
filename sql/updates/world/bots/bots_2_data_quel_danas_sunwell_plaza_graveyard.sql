-- A player who holds Light's Last Stand revives at the Sunwell entrance beside Lady Liadrin, never at the landing above the Void ramp.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=27 AND `SourceGroup`=16182 AND `SourceEntry`=91153;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(27, 16182, 91153, 0, 0, 47, 0, 86852, 10, 0, '', 1, 'Graveyard - Light\'s Summons landing - not while Light\'s Last Stand is held');
