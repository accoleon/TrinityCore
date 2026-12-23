-- Kirin Tor Recovery (65977): the Elemental Drainer 376166 (goober, playerCast) casts 373174 Disabling, a
-- SPELL_EFFECT_DUMMY whose TargetB is TARGET_UNIT_NEARBY_ENTRY (38). With no implicit-target condition the
-- spell picks no unit; the condition names the Dying Mage 189769, the creature each drainer stands under.
-- The Dying Mage's spell hit credits objective 423658 (monster 189769) to the player who cast it, ends its
-- dying channel 373184 and despawns it at once for 30 s: the next use of the same drainer finds no mage in
-- reach and credits nothing.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=373174;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 373174, 0, 0, 31, 0, 3, 189769, 0, '', 'Disabling - target Dying Mage');

DELETE FROM `smart_scripts` WHERE `entryorguid`=189769 AND `source_type`=0 AND (`id`, `link`) IN ((1, 2), (2, 3), (3, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(189769, 0, 1, 2, 8, 373174, 33, 189769, 0, 7, 'Dying Mage - On Spellhit Disabling - Quest Credit to Invoker'),
(189769, 0, 2, 3, 61, 0, 28, 373184, 0, 1, 'Dying Mage - Linked - Remove Aura'),
(189769, 0, 3, 0, 61, 0, 41, 0, 30, 1, 'Dying Mage - Linked - Despawn, respawn 30 s');
