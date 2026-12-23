-- SmartAI of the LoreWalker creatures re-homed by tools/tdb-port --remap-large-entries (9100000..9188607 -> 8300000..8388607,
-- new = old - 9100000 + 8300000): the rows are keyed by the new entry, and an action or target param naming a remapped
-- entry names its new id. A row whose entry has no creature_template here, or whose gossip menu does not exist, is left out.
-- The Prideful Hoplite casts are independent in-combat timers (link 0).

DELETE FROM `creature_template` WHERE `entry` IN (8300204, 8300231, 8300247, 8300337, 8300394, 8300420, 8300447, 8300489, 8300671, 8300687, 8300699, 8300706, 8300708, 8300709);
INSERT INTO `creature_template` (`entry`, `KillCredit1`, `name`, `femaleName`, `subname`, `IconName`, `RequiredExpansion`, `faction`, `npcflag`, `Classification`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags2`, `type`, `AIName`, `VerifiedBuild`) VALUES
(8300204, 59138, 'Spike Trap', '', '', 'speak', 0, 190, 0, 0, 2000, 2000, 1, 0, 10, 'SmartAI', 52188),
(8300231, 0, 'Dawnchaser Captive', '', '', 'speak', 0, 1734, 3, 1, 2000, 2000, 1, 0, 7, 'SmartAI', 53040),
(8300247, 0, 'Compelled Venthyr', '', '', 'speak', 0, 35, 3, 0, 2000, 2000, 1, 0, 7, 'SmartAI', 53040),
(8300337, 189528, 'Electrocuted Winterpelt', '', NULL, 'speak', 0, 35, 3, 0, 0, 0, 1, 0, 7, 'SmartAI', 57534),
(8300394, 170170, 'Prideful Hoplite', '', NULL, NULL, 0, 3169, 0, 0, 2000, 0, 1, 2048, 7, 'SmartAI', 58162),
(8300420, 0, 'Defender', '', NULL, NULL, 0, 1665, 0, 1, 2000, 0, 1, 2048, 7, 'SmartAI', 0),
(8300447, 0, 'Mask of Bwonsamdi', '', NULL, NULL, 0, 35, 3, 0, 0, 0, 1, 0, 10, 'SmartAI', 59538),
(8300489, 137862, 'Oily Sandbill Piper', '', '', 'speak', 0, 35, 3, 1, 2000, 2000, 1, 2048, 2, 'SmartAI', 60568),
(8300671, 103638, 'Bound Goat', '', '', 'speak', 6, 35, 3, 0, 2000, 2000, 1, 2048, 1, 'SmartAI', 66384),
(8300687, 85421, 'Infected Lumberjack', '', '', 'questinteract', 0, 35, 3, 0, 0, 0, 1, 0, 7, 'SmartAI', 66384),
(8300699, 0, 'Player', '', 'Alliance Player', 'questinteract', 0, 123, 3, 0, 0, 0, 1, 0, 7, 'SmartAI', 66384),
(8300706, 60862, 'Gushing Mist ', '', '', 'speak', 0, 35, 3, 0, 2000, 0, 1, 0, 7, 'SmartAI', 66384),
(8300708, 61364, 'Egg', '', '', 'speak', 0, 190, 3, 0, 2000, 0, 1, 0, 7, 'SmartAI', 66384),
(8300709, 61363, 'Egg', '', '', 'speak', 0, 190, 3, 0, 2000, 0, 1, 0, 7, 'SmartAI', 66384);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (8300204, 8300231, 8300247, 8300337, 8300394, 8300420, 8300447, 8300489, 8300671, 8300687, 8300699, 8300706, 8300708, 8300709);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `action_param_string`, `target_type`, `target_param1`, `target_param_string`, `comment`) VALUES
(8300204, 0, 2, 0, 64, 0, 0, 0, 0, 33, 83781, 0, '', 7, 0, '', 'Spike Trap - On gossip hello - Invoker: Kill credit Spike Trap'),
(8300204, 0, 3, 0, 64, 0, 0, 0, 0, 33, 59138, 0, '', 7, 0, '', 'Spike Trap - On gossip hello - Invoker: Kill credit Koro Mistwalker'),
(8300231, 0, 100, 0, 64, 0, 0, 0, 0, 33, 58585, 0, '', 7, 0, '', 'Dawnchaser Captive - On gossip hello - Invoker: Kill credit Birth Scene Credit'),
(8300231, 0, 101, 0, 64, 0, 0, 0, 0, 33, 58608, 0, '', 7, 0, '', 'Dawnchaser Captive - On gossip hello - Invoker: Kill credit Dawnchaser Captive'),
(8300231, 0, 105, 0, 64, 0, 0, 0, 0, 33, 8300231, 0, '', 7, 0, '', 'Dawnchaser Captive - On gossip hello - Invoker: Kill credit Dawnchaser Captive'),
(8300247, 0, 100, 0, 64, 0, 0, 0, 0, 33, 8300247, 0, '', 7, 0, '', 'Compelled Venthyr - On gossip hello - Invoker: Kill credit Compelled Venthyr'),
(8300247, 0, 101, 0, 64, 0, 0, 0, 0, 33, 166101, 0, '', 7, 0, '', 'Compelled Venthyr - On gossip hello - Invoker: Kill credit Credit - Compelled Venthyr Resolved'),
(8300247, 0, 102, 0, 64, 0, 0, 0, 0, 41, 1, 30000, '', 1, 0, '', 'Compelled Venthyr - On gossip hello - Self: Despawn in 30000 ms'),
(8300337, 0, 100, 0, 64, 0, 0, 0, 0, 33, 189528, 0, '', 7, 0, '', 'Electrocuted Winterpelt - On gossip hello - Invoker: Kill credit [DNT] Investigation Kill Credit'),
(8300394, 0, 10000, 0, 0, 10000, 20000, 20000, 30000, 11, 328318, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Furious Strike'),
(8300394, 0, 10001, 0, 0, 10000, 20000, 20000, 30000, 11, 328318, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Furious Strike'),
(8300394, 0, 10002, 0, 0, 10000, 20000, 20000, 30000, 11, 344663, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Shattered Psyche'),
(8300394, 0, 10003, 0, 0, 10000, 20000, 20000, 30000, 11, 344663, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Shattered Psyche'),
(8300394, 0, 10004, 0, 0, 10000, 20000, 20000, 30000, 11, 322470, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Shield Slam'),
(8300394, 0, 10005, 0, 0, 10000, 20000, 20000, 30000, 11, 322470, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Shield Slam'),
(8300394, 0, 10006, 0, 0, 10000, 20000, 20000, 30000, 11, 364355, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Strip Advantage'),
(8300394, 0, 10007, 0, 0, 10000, 20000, 20000, 30000, 11, 364355, 0, '', 2, 0, '', 'Prideful Hoplite - In combat every 20-30 s - Victim: Cast Strip Advantage'),
(8300420, 0, 0, 0, 1, 1000, 1000, 1000, 1000, 49, 0, 0, '', 25, 15, '', 'Defender - Out of combat every 1 s - Closest enemy creature within 15 yd: Attack'),
(8300447, 0, 100, 0, 64, 0, 0, 0, 0, 33, 8300447, 0, '', 7, 0, '', 'Mask of Bwonsamdi - On gossip hello - Invoker: Kill credit Mask of Bwonsamdi'),
(8300447, 0, 106, 0, 64, 0, 0, 0, 0, 33, 172885, 0, '', 7, 0, '', 'Mask of Bwonsamdi - On gossip hello - Invoker: Kill credit Kill Credit'),
(8300489, 0, 100, 0, 64, 0, 0, 0, 0, 33, 137862, 0, '', 7, 0, '', 'Oily Sandbill Piper - On gossip hello - Invoker: Kill credit Oily Sandbill Piper'),
(8300489, 0, 101, 0, 64, 0, 0, 0, 0, 41, 1, 20, '', 1, 0, '', 'Oily Sandbill Piper - On gossip hello - Self: Despawn in 20 ms'),
(8300671, 0, 101, 0, 64, 0, 0, 0, 0, 33, 103638, 0, '', 7, 0, '', 'Bound Goat - On gossip hello - Invoker: Kill credit Kill Credit: "Survival of the Fittest" - All'),
(8300671, 0, 102, 0, 64, 0, 0, 0, 0, 41, 1, 20, '', 1, 0, '', 'Bound Goat - On gossip hello - Self: Despawn in 20 ms'),
(8300687, 0, 101, 0, 64, 0, 0, 0, 0, 33, 85421, 0, '', 7, 0, '', 'Infected Lumberjack - On gossip hello - Invoker: Kill credit Infected Goblin'),
(8300687, 0, 102, 0, 64, 0, 0, 0, 0, 41, 1, 20, '', 1, 0, '', 'Infected Lumberjack - On gossip hello - Self: Despawn in 20 ms'),
(8300699, 0, 0, 0, 1, 1000, 1000, 1000, 1000, 49, 0, 0, '', 25, 5, '', 'Player - Out of combat every 1 s - Closest enemy creature within 5 yd: Attack'),
(8300706, 0, 101, 0, 64, 0, 0, 0, 0, 33, 60862, 0, '', 7, 0, '', 'Gushing Mist - On gossip hello - Invoker: Kill credit Steam Bunny'),
(8300706, 0, 102, 0, 64, 0, 0, 0, 0, 41, 1, 20, '', 1, 0, '', 'Gushing Mist - On gossip hello - Self: Despawn in 20 ms'),
(8300708, 0, 101, 0, 64, 0, 0, 0, 0, 33, 61363, 0, '', 7, 0, '', 'Egg - On gossip hello - Invoker: Kill credit Weapons Credit'),
(8300709, 0, 101, 0, 64, 0, 0, 0, 0, 33, 61364, 0, '', 7, 0, '', 'Egg - On gossip hello - Invoker: Kill credit Eggs Credit');
