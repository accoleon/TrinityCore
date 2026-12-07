-- Meeting Kalecgos (65688): Supply Portal 188915 credits "Bag of Helpful Goods requested" when its gossip opens
-- (SmartAI GOSSIP_HELLO -> KILLEDMONSTER 188915) and sells Bag of Helpful Goods 191954 at no cost.
-- Ported from LoreWalker: creature_template_gossip 4107, the SmartAI row and the npc_vendor row.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 | 128, `AIName` = 'SmartAI' WHERE `entry` = 188915;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 188915 AND `MenuID` = 4107;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(188915, 4107, 0);

DELETE FROM `smart_scripts` WHERE `entryorguid` = 188915 AND `source_type` = 0 AND `id` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`,
  `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`,
  `target_type`, `target_param1`, `comment`) VALUES
(188915, 0, 0, 0, 64, 0, 100, 0, 0, 0, 0, 0, 33, 188915, 0, 7, 0, 'Supply Portal - On gossip hello - Quest credit ''Bag of Helpful Goods requested''');

DELETE FROM `npc_vendor` WHERE `entry` = 188915 AND `item` = 191954 AND `ExtendedCost` = 0 AND `type` = 1;
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `type`, `BonusListIDs`, `PlayerConditionID`, `IgnoreFiltering`, `VerifiedBuild`) VALUES
(188915, 0, 191954, 0, 0, 0, 1, NULL, 0, 1, 0);
