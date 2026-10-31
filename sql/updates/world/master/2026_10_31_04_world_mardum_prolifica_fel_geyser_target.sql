-- Item 888: Prolifica's Fel Geyser (197217) targets TARGET_UNIT_SRC_AREA_ENTRY with no implicit-target condition, so its
-- periodic aura (triggering 197221, a dest-dest spell) landed on any unit in range - a player's Shivarra Destroyer
-- summon among them, where the triggered cast crashed the worldserver in Spell::SelectImplicitDestDestTargets ->
-- WorldObject::MovePositionToFirstCollision (slice core, 2026-10-31). The spell is for the Fel Geysers (100257) only.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 197217;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 197217, 0, 0, 51, 0, 5, 100257, 0, '', 0, 0, 0, '', 'Prolifica - Fel Geyser - target Fel Geyser');
