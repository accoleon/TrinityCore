-- Kirin Tor Recovery (65977): the Elemental Drainer 376166 (goober, playerCast) casts 373174 Disabling, a
-- SPELL_EFFECT_DUMMY whose TargetB is TARGET_UNIT_NEARBY_ENTRY (38). With no implicit-target condition the
-- spell picks no unit; the condition names the Dying Mage 189769, the creature each drainer stands under.
-- The Dying Mage's spell hit credits objective 423658 (monster 189769) to the player who cast it, ends its
-- dying channel 373184 and despawns it at once for 30 s: the next use of the same drainer finds no mage in
-- reach and credits nothing.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 373174;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 373174, 0, 0, 31, 0, 3, 189769, 0, '', 0, 0, 0, '', 'Disabling - target Dying Mage');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 189769 AND `source_type` = 0 AND `id` IN (1, 2, 3);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(189769, 0, 1, 2, '', 8, 0, 100, 0, 373174, 0, 0, 0, 0, '', 33, 189769, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Dying Mage - On Spellhit Disabling - Quest Credit to Invoker'),
(189769, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 28, 373184, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Dying Mage - Linked - Remove Aura'),
(189769, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 0, 30, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Dying Mage - Linked - Despawn, respawn 30 s');
