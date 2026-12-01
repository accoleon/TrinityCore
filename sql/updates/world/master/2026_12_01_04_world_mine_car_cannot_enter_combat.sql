-- Mine Car 28817 (quest 12701 Massacre At Light's Point) never enters combat.
-- The car is summoned by the player's Hide In Mine Car 52463 -> 52462 (SummonProperties 493, Control 4 = vehicle),
-- so it is a Minion owned by its rider with no threat list. When the rider boards while fighting, VehicleJoinEvent::Execute
-- (Vehicle.cpp) adds the car to the threat list of every unit the rider threatens, which puts the car in
-- combat; at the fight's end SmartAI::EnterEvadeMode takes its owner branch and makes the car follow its own
-- passenger instead of the Scarlet Miner 28841 its SET_FOLLOW (Drag Mine Cart 52595) chose, so the car stands still
-- (the car's SmartAI _followGUID branch is never reached while it has an owner).
-- CREATURE_FLAG_EXTRA_CANNOT_ENTER_COMBAT (0x2000) keeps CombatManager::CanBeginCombat false for the car.
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x2000 WHERE `entry` = 28817;
