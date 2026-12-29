-- See a Mana 'bout a Wyrm (91348): "Return to Ranger Astarae" (credit 247395) opens the Mysterious Bloom's objective, and nothing
-- gave it. The Ranger Astarae of that quest credits a player who comes back with the eight wyrms done. The 12 yd are an estimate.
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 247395;
DELETE FROM `smart_scripts` WHERE `entryorguid` = -99482684 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(-99482684, 0, 0, 0, 10, 0, 100, 0, 1, 12, 0, 0, 1, 33, 247395, 7, 'Ranger Astarae - Out of combat, player within 12 yd - Credit Return to Ranger Astarae');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = -99482684 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, -99482684, 0, 0, 48, 464036, 0, 8, 0, 'Ranger Astarae - the eight Agitated Wyrms are assisted'),
(22, 1, -99482684, 0, 0, 48, 464043, 0, 0, 0, 'Ranger Astarae - the return is not credited yet');
