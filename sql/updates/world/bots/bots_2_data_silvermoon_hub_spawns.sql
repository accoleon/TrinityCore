-- - Silvermoon City (map 0, zone 15969) hub: 18-NPC roster spawns + functional content.
-- Positions come from the wowhead pins (uiMap 2393) converted with DB2Manager::Zone2MapCoordinates
-- (UiMapAssignment 68573) - docs/evidence/332-hub-floor-probe/EVIDENCE.md, local://332-hub-spawns.md.
-- z values are the client-measured floors from that probe slice; 239630 uses the owner's in-client
-- .gps reading (Z 53.474922, orientation 1.630142, subzone 16645 Wayfarer's Rest).
-- Phasing: every new hub spawn is in the PLAIN phase (PhaseId 0) so a
-- character past the phased intro sees it too; only 235787 (Sanctum of Light) keeps 27428, mirroring
-- shipped row 11000754, and the shipped scene actors keep 27731.
-- Functional content is mined from
-- third-party-cores/stefalwow/sql/custom/world/Misc/2026_06_26_01_custom_sniffs.sql (build 66263).
-- Vendor stocks: 239630 mined there and corroborated by the owner's wowhead Sells paste; 247804
-- (Innkeeper Delaniel) = the same 11 items (wowhead live); 264056 = 12 decor items (wowhead live).
-- 235787 (Lor'themar Theron at the Sanctum of Light, 16333) is NOT spawned here: the shipped TDB row
-- 11000754 already places him there (same area/phase and guid 11000754), so a second row would show two
-- Lor'themars. Only the gossip rows below are authored for him; they key on the template.
-- 1. Spawns (custom guid range 11xxxxxx; free from 11800200 upward)
-- The range still covers 11800217: an earlier revision of this file inserted a Sanctum Lor'themar row
-- there, and the DELETE must remove that stale row as well as the 17 spawned below.
-- Innkeeper Jovia (owner .gps)
-- Innkeeper Delaniel
-- Auctioneer Vynna
-- Auctioneer Jenath
-- Auctioneer Feynna
-- Auctioneer Caidori
-- Auctioneer Ithillan
-- Auctioneer Tandron
-- Skymaster Skyles
-- Ceera (the bank's floor on the navmesh; z 90 is its roof)
-- Magistrix Narinth
-- Guard Captain Goldblade
-- Archmage Celindra
-- General Amias Bellamy (ground-level pin)
-- Sin'dorei Fruit Vendor
-- Rugged Stablehand (mid pin; z 44.1 = console ResolveGroundHeight)
-- Disguised Decor Duel Vendor
-- 2. creature_template: npcflag by role (enum names in the evidence table) + missing subnames
-- UNIT_NPC_FLAG_GOSSIP 0x1 | VENDOR 0x80 | FLIGHTMASTER 0x2000 | INNKEEPER 0x10000 |
-- BANKER 0x20000 | AUCTIONEER 0x200000 | STABLEMASTER 0x400000
-- GOSSIP|VENDOR|INNKEEPER (Innkeeper Jovia; vendor list below)
-- GOSSIP|VENDOR|INNKEEPER (Innkeeper Delaniel; vendor list below = Jovia's)
-- AUCTIONEER
-- GOSSIP|FLIGHTMASTER (Skymaster Skyles)
-- GOSSIP|BANKER (Ceera)
-- GOSSIP (Magistrix Narinth, Archmage Celindra: portal trainers)
-- GOSSIP (Guard Captain Goldblade)
-- GOSSIP (General Amias Bellamy)
-- STABLEMASTER (Rugged Stablehand)
-- GOSSIP|VENDOR (Disguised Decor Duel Vendor; 12-item decor list below)
-- 3. Gossip content (mined from stefalwow 2026_06_26_01_custom_sniffs.sql, build 66263)
-- Innkeeper Jovia
-- General Amias Bellamy
-- Lor'themar Theron
-- 239630 Innkeeper Jovia
-- 239639 Skymaster Skyles
-- 261304 Archmage Celindra
-- 239673 Magistrix Narinth
-- 239664 Ceera
-- 248629 General Amias Bellamy
-- 240936 Guard Captain Goldblade
-- 235787 Lor'themar Theron
-- npc_text 8618/7778/30684/5879/9564 already ship in this world DB; only the three hub texts are new.
-- 4. npc_vendor - Innkeeper Jovia (owner-supplied reference: wowhead npc=239630; list from the
-- build-66263 sniff, corroborated by the owner's wowhead Sells paste) and Innkeeper Delaniel
-- (wowhead live: the same 11 items, same slots/prices).

DELETE FROM `creature` WHERE `guid` IN (11800201, 11800202, 11800203, 11800204, 11800205, 11800206, 11800207, 11800208, 11800209, 11800210, 11800211, 11800213, 11800214, 11800215, 11800216);
INSERT INTO `creature` (`guid`, `id`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `VerifiedBuild`) VALUES
(11800201, 247804, 15969, 16644, 8609.26, -5215.6, 78.15481, 66198),
(11800202, 239621, 15969, 16079, 8351.08, -4766.6, 73.08827, 66198),
(11800203, 239625, 15969, 16079, 8354.82, -4772.22, 72.057625, 66198),
(11800204, 239628, 15969, 16079, 8343.6, -4760.99, 72.05968, 66198),
(11800205, 243111, 15969, 16084, 8418.43, -5238.05, 64.77604, 66198),
(11800206, 243113, 15969, 16084, 8418.43, -5226.83, 64.77434, 66198),
(11800207, 243114, 15969, 16084, 8418.43, -5221.22, 64.74633, 66198),
(11800208, 239639, 15969, 16079, 8440.88, -4766.6, 49.00751, 66198),
(11800209, 239664, 15969, 16079, 8553.13, -4760.99, 22.46, 66198),
(11800210, 239673, 15969, 16079, 8553.13, -4811.5, 45.546204, 66198),
(11800211, 240936, 15969, 15969, 8459.59, -5019.17, 66.850464, 66198),
(11800213, 248629, 15969, 16079, 8594.29, -4615.07, 18.751549, 66198),
(11800214, 249174, 15969, 16079, 8657.9, -4654.35, 18.752056, 66198),
(11800215, 251062, 15969, 16088, 8268.76, -4182.9, 44.1, 66198),
(11800216, 264056, 15969, 16088, 8339.86, -4216.58, 51.929867, 66198);

UPDATE `creature_template` SET `faction`=35, `npcflag`=2097152 WHERE `entry` IN (239621, 239625, 239628, 243113, 243114);
UPDATE `creature_template` SET `faction`=35, `npcflag`=65665 WHERE `entry` IN (239630, 247804);
UPDATE `creature_template` SET `faction`=35, `npcflag`=8193 WHERE `entry`=239639;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1 WHERE `entry` IN (240936, 248629);
UPDATE `creature_template` SET `subname`='Stable Master', `faction`=35, `npcflag`=4194304 WHERE `entry`=251062;
UPDATE `creature_template` SET `faction`=35, `npcflag`=129 WHERE `entry`=264056;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (235787, 239630, 239639, 239664, 239673, 240936, 248629, 261304);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(235787, 38452, 66263),
(239630, 38471, 66263),
(239639, 38475, 66263),
(239664, 38476, 66263),
(239673, 38477, 66263),
(240936, 38604, 66263),
(248629, 40066, 66263),
(261304, 42681, 66263);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38452, 38471, 38475, 38476, 38477, 38604, 40066, 42681);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(38452, 237865, 66263),
(38471, 8618, 66263),
(38475, 7778, 66263),
(38476, 9564, 66263),
(38477, 5879, 66263),
(38604, 237343, 66263),
(40066, 237567, 66263),
(42681, 30684, 66263);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38452, 38471, 38475, 38476, 38604, 40066);
DELETE FROM `gossip_menu_option` WHERE `MenuID`=38477 AND `OptionID` IN (1, 2);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Flags`, `GossipNpcOptionID`, `VerifiedBuild`) VALUES
(38452, 132633, 0, 0, '<Listen to the discussion.>', 0, 1, NULL, 66263),
(38452, 132632, 1, 0, '|cFFFF0000<Skip conversation>|r I expect you\'ll sort things out.', 0, 1, NULL, 66263),
(38452, 134143, 2, 0, 'What now?', 0, 1, NULL, 0),
(38471, 132668, 0, 5, 'Bind your hearthstone to this inn.', 2822, 0, 58723, 66263),
(38471, 132667, 1, 1, 'Let me browse your goods.', 2823, 0, NULL, 66263),
(38471, 132666, 2, 0, 'Lor\'themar has allowed us to stay for now. We\'ll need lodging.', 0, 1, NULL, 66263),
(38471, 134012, 3, 0, 'The Alliance will be staying here temporarily - lodging will be needed.', 0, 1, NULL, 0),
(38475, 132675, 0, 2, 'Show me where I can fly.', 12271, 0, NULL, 66263),
(38475, 132674, 1, 0, 'Lor\'themar has requested that we be allowed to use your dragonhawks for travel.', 0, 1, NULL, 66263),
(38475, 134010, 2, 0, 'The Alliance will be staying here temporarily. They\'ll need transportation.', 0, 1, NULL, 0),
(38476, 132677, 0, 6, 'I would like to check my deposit box.', 3398, 0, NULL, 66263),
(38476, 132676, 1, 0, 'Lor\'themar has requested that we be allowed to use your services.', 0, 1, NULL, 66263),
(38476, 134013, 2, 0, 'The Alliance will be staying here temporarily.', 0, 1, NULL, 0),
(38477, 134011, 2, 0, 'The Alliance will be staying longer than expected. We\'ll need your Stormwind portal to remain.', 0, 1, NULL, 0),
(38477, 132678, 1, 0, 'Lor\'themar has allowed us to stay in the city for the time being. We\'ll need access to your portals.', 0, 1, NULL, 66263),
(38604, 132828, 0, 0, 'The Alliance will be staying here slightly longer than expected.', 0, 1, NULL, 66263),
(40066, 135224, 0, 0, '<Offer greeting.>', 0, 1, NULL, 66263);

DELETE FROM `npc_text` WHERE `ID` IN (237343, 237567, 237865);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(237343, 1, 285778, 66263),
(237567, 1, 294564, 66263),
(237865, 1, 283845, 66263);

DELETE FROM `npc_vendor` WHERE `entry` IN (239630, 247804, 264056);
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `ExtendedCost`, `type`, `VerifiedBuild`) VALUES
(239630, 1, 260254, 0, 1, 66263),
(239630, 2, 260255, 0, 1, 66263),
(239630, 5, 260256, 0, 1, 66263),
(239630, 6, 260257, 0, 1, 66263),
(239630, 3, 260258, 0, 1, 66263),
(239630, 4, 260259, 0, 1, 66263),
(239630, 7, 260260, 0, 1, 66263),
(239630, 8, 260261, 0, 1, 66263),
(239630, 9, 260262, 0, 1, 66263),
(239630, 10, 260263, 0, 1, 66263),
(239630, 11, 260264, 0, 1, 66263),
(247804, 1, 260254, 0, 1, 66263),
(247804, 2, 260255, 0, 1, 66263),
(247804, 5, 260256, 0, 1, 66263),
(247804, 6, 260257, 0, 1, 66263),
(247804, 3, 260258, 0, 1, 66263),
(247804, 4, 260259, 0, 1, 66263),
(247804, 7, 260260, 0, 1, 66263),
(247804, 8, 260261, 0, 1, 66263),
(247804, 9, 260262, 0, 1, 66263),
(247804, 10, 260263, 0, 1, 66263),
(247804, 11, 260264, 0, 1, 66263),
(264056, 1, 268457, 0, 1, 66198),
(264056, 2, 269613, 0, 1, 66198),
(264056, 3, 269614, 0, 1, 66198),
(264056, 4, 269636, 0, 1, 66198),
(264056, 5, 269641, 0, 1, 66198),
(264056, 6, 271162, 0, 1, 66198),
(264056, 7, 272441, 0, 1, 66198),
(264056, 8, 272442, 0, 1, 66198),
(264056, 9, 272443, 0, 1, 66198),
(264056, 10, 272444, 0, 1, 66198),
(264056, 11, 272445, 0, 1, 66198),
(264056, 12, 272446, 0, 1, 66198);

-- Lor'themar's talk of Fractured (86650): the option and its credit while the quest needs it.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=38452 AND `SourceEntry`=2;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 38452, 2, 0, 0, 47, 0, 86650, 8, 0, 0, 'Lor\'themar Theron - option 2 while Fractured is in progress');
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=235787;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=235787;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(235787, 0, 0, 1, 62, 38452, 2, 72, 0, 7, 'Lor\'themar Theron - Option 2 selected - Close Gossip'),
(235787, 0, 1, 0, 61, 0, 0, 33, 245704, 7, 'Lor\'themar Theron - Option 2 selected - Quest Credit');
