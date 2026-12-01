-- Item 1321: the Scarlet Miner 28841 drags the Mine Car 28817 (Drag Mine Cart 52595: the car follows the miner) along
-- path 23072801 or 23072809, whose MoveType 1 runs the miner at run speed. Its 'On just summoned' row set the miner to
-- walk, and FollowMovementGenerator moves the car at the walk or run speed of the unit it follows (target->IsWalking()):
-- the car walked (2.5 yd/s) behind a miner that ran, and was 100-160 yd behind when the miner reached its path end and
-- despawned it (action list 2884102) - the rider was set down on the beach among the Scarlet Fleet Defenders. Set to
-- run, the car keeps the miner's pace to the path end.
UPDATE `smart_scripts` SET `action_param1` = 1, `comment` = 'Scarlet Miner - On just summoned - Set Run on'
WHERE `entryorguid` = 28841 AND `source_type` = 0 AND `id` = 0 AND `action_type` = 59;
