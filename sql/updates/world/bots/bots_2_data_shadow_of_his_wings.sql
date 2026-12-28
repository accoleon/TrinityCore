-- The Shadow of His Wings (65691), The Waking Shores: the two objects beside the cave floor that strengthen the player
-- against Cygenoth. Twilight Strength 381397 casts Twilight Aegis 388343 (all stats +5%, maximum health -10%), Fate
-- Barrier 381281 casts 387854 (30% chance when hit to gain an absorb shield, at most every 15 s), both on the user.

DELETE FROM `gameobject` WHERE `guid` IN (99816673, 99816674);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99816673, 381397, 2444, 2889.82, 1862.14, 110.438, 0, 0, 1, 60, 255, 1),
(99816674, 381281, 2444, 2903.77, 1893.99, 111.415, 6.27753, -0.00282669, 0.999996, 60, 255, 1);

-- The leader of the Worldbreakers changes with the quest. Its reward spell 369041 removes phase 18154, Cygenoth's, and
-- Doventhal the Chosen is the leader who follows (Same as the Old Boss 65840: "It is time for a new leader"). So
-- Cygenoth is there until the quest is rewarded, and Doventhal, on the ledge above him, from then on.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (186118, 186163);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 186118, 0, 0, 47, 0, 65691, 64, 0, '', 1, 'Cygenoth is seen until quest 65691 is rewarded'),
(32, 5, 186163, 0, 0, 47, 0, 65691, 64, 0, '', 0, 'Doventhal the Chosen is seen once quest 65691 is rewarded');

-- Cygenoth is each player's fight, and everyone on the quest needs the one spawn: an elite's corpse decay and the
-- spawn's own delay together keep him away for ten minutes after a kill. His corpse stays 30 s for its loot and he is
-- back 5 s later (both times are estimates).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 186118 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(186118, 0, 0, 0, 6, 0, 100, 0, 0, 0, 0, 0, 41, 30000, 5, 1, 'Cygenoth - On Death - Despawn in 30 s, respawn 5 s later');
