-- Arcane Pruning (65709): Bag of Helpful Goods 191953 yields the Ley Scepter 191952; the scepter repairs the North
-- (188858) and East (192721) Arcane Distortations.
DELETE FROM `spell_script_names` WHERE `spell_id` IN (377942, 371689);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(377942, 'spell_azure_span_searching_through_bag'),
(371689, 'spell_azure_span_ley_scepter');

-- Ley Scepter 371689 effect 0 (TARGET_UNIT_NEARBY_ENTRY) channels into either distortion.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 371689;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 371689, 0, 0, 31, 0, 3, 188858, 0, 0, 0, 0, '', 'Ley Scepter - target Arcane Distortation'),
(13, 1, 371689, 0, 1, 31, 0, 3, 192721, 0, 0, 0, 0, '', 'Ley Scepter - target Eastern Arcane Distortation');
