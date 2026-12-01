-- Item 1043: quest 27453 Catalysm. Betina's Flask (61284) casts 85144 Gather Liquid Sample (DUMMY on TARGET_UNIT_TARGET_ANY,
-- CREATE_ITEM 61285 Active Liquid Plague Agent on the caster). The spell works on the living elementals of Lake Mereldar only;
-- Spell::CheckCast tests these rows against ConditionTarget 1, the explicit target, so a cast on the caster or with no target is refused.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceEntry` = 85144;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 85144, 0, 0, 31, 1, 3, 8519, 0, '', 0, 13, 0, '', 'Gather Liquid Sample: target Blighted Surge'),
(17, 0, 85144, 0, 1, 31, 1, 3, 8520, 0, '', 0, 13, 0, '', 'Gather Liquid Sample: target Plague Ravager');
