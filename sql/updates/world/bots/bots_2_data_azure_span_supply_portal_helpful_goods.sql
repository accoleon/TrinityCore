-- Meeting Kalecgos (65688): Supply Portal 188915 credits "Bag of Helpful Goods requested" when its gossip opens
-- (SmartAI GOSSIP_HELLO -> KILLEDMONSTER 188915) and sells Bag of Helpful Goods 191954 at no cost.
-- Ported from LoreWalker: creature_template_gossip 4107, the SmartAI row and the npc_vendor row.

UPDATE `creature_template` SET `faction`=35, `npcflag`=131, `AIName`='SmartAI' WHERE `entry`=188915;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=188915;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(188915, 4107);

DELETE FROM `npc_vendor` WHERE `entry`=188915;
INSERT INTO `npc_vendor` (`entry`, `item`, `ExtendedCost`, `type`, `IgnoreFiltering`) VALUES
(188915, 191954, 0, 1, 1);

DELETE FROM `smart_scripts` WHERE `entryorguid`=188915 AND `source_type`=0 AND `id`=0 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(188915, 0, 0, 0, 64, 33, 188915, 7, 'Supply Portal - On gossip hello - Quest credit \'Bag of Helpful Goods requested\'');
