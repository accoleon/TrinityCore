-- Item 332 - Silvermoon City (map 0, zone 15969) hub: 18-NPC roster spawns + functional content.
--
-- Positions come from the wowhead pins (uiMap 2393) converted with DB2Manager::Zone2MapCoordinates
-- (UiMapAssignment 68573) - docs/evidence/332-hub-floor-probe/EVIDENCE.md, local://332-hub-spawns.md.
-- z values are the client-measured floors from that probe slice; 239630 uses the owner's in-client
-- .gps reading (Z 53.474922, orientation 1.630142, subzone 16645 Wayfarer's Rest).
-- Phasing (owner decision 2026-10-03): every new hub spawn is in the PLAIN phase (PhaseId 0) so a
-- character past the phased intro sees it too; only 235787 (Sanctum of Light) keeps 27428, mirroring
-- shipped row 11000754, and the shipped scene actors keep 27731.
-- Functional content is mined from
-- third-party-cores/stefalwow/sql/custom/world/Misc/2026_06_26_01_custom_sniffs.sql (build 66263).
-- Vendor stocks: 239630 mined there and corroborated by the owner's wowhead Sells paste; 247804
-- (Innkeeper Delaniel) = the same 11 items (wowhead live); 264056 = 12 decor items (wowhead live).
-- 235787 (Lor'themar Theron at the Sanctum of Light, 16333) is NOT spawned here: the shipped TDB row
-- 11000754 already places him there (same area/phase and guid 11000754), so a second row would show two
-- Lor'themars.  Only the gossip rows below are authored for him; they key on the template.

-- ---------------------------------------------------------------------------------------------
-- 1. Spawns (custom guid range 11xxxxxx; free from 11800200 upward)
-- ---------------------------------------------------------------------------------------------
-- The range still covers 11800217: an earlier revision of this file inserted a Sanctum Lor'themar row
-- there, and the DELETE must remove that stale row as well as the 17 spawned below.
DELETE FROM `creature` WHERE `guid` BETWEEN 11800200 AND 11800217;
INSERT INTO `creature`
(`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`VerifiedBuild`) VALUES
(11800200,239630,0,15969,16645,'0',0,0,0,-1,0,0,8459.59,-4912.53,53.474922,1.630142,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Innkeeper Jovia (owner .gps)
(11800201,247804,0,15969,16644,'0',0,0,0,-1,0,0,8609.26,-5215.60,78.15481,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Innkeeper Delaniel
(11800202,239621,0,15969,16079,'0',0,0,0,-1,0,0,8351.08,-4766.60,73.08827,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Auctioneer Vynna
(11800203,239625,0,15969,16079,'0',0,0,0,-1,0,0,8354.82,-4772.22,72.057625,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Auctioneer Jenath
(11800204,239628,0,15969,16079,'0',0,0,0,-1,0,0,8343.60,-4760.99,72.05968,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Auctioneer Feynna
(11800205,243111,0,15969,16084,'0',0,0,0,-1,0,0,8418.43,-5238.05,64.77604,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Auctioneer Caidori
(11800206,243113,0,15969,16084,'0',0,0,0,-1,0,0,8418.43,-5226.83,64.77434,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Auctioneer Ithillan
(11800207,243114,0,15969,16084,'0',0,0,0,-1,0,0,8418.43,-5221.22,64.74633,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Auctioneer Tandron
(11800208,239639,0,15969,16079,'0',0,0,0,-1,0,0,8440.88,-4766.60,49.00751,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Skymaster Skyles
(11800209,239664,0,15969,16079,'0',0,0,0,-1,0,0,8553.13,-4760.99,90.22427,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Ceera
(11800210,239673,0,15969,16079,'0',0,0,0,-1,0,0,8553.13,-4811.50,45.546204,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Magistrix Narinth
(11800211,240936,0,15969,15969,'0',0,0,0,-1,0,0,8459.59,-5019.17,66.850464,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Guard Captain Goldblade
(11800212,261304,0,15969,16082,'0',0,0,0,-1,0,0,8564.36,-4817.12,71.762436,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Archmage Celindra
(11800213,248629,0,15969,16079,'0',0,0,0,-1,0,0,8594.29,-4615.07,18.751549,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- General Amias Bellamy (ground-level pin)
(11800214,249174,0,15969,16079,'0',0,0,0,-1,0,0,8657.90,-4654.35,18.752056,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Sin'dorei Fruit Vendor
(11800215,251062,0,15969,16088,'0',0,0,0,-1,0,0,8268.76,-4182.90,44.1,0,120,0,0,0,NULL,NULL,NULL,NULL,66198), -- Rugged Stablehand (mid pin; z 44.1 = console ResolveGroundHeight)
(11800216,264056,0,15969,16088,'0',0,0,0,-1,0,0,8339.86,-4216.58,51.929867,0,120,0,0,0,NULL,NULL,NULL,NULL,66198); -- Disguised Decor Duel Vendor (z corrected 2026-10-02: client FloorZ 51.929867 / resting Z 51.929806 at the authored pin; 61.41779 was not a surface there)

-- ---------------------------------------------------------------------------------------------
-- 2. creature_template: npcflag by role (enum names in the evidence table) + missing subnames
--    UNIT_NPC_FLAG_GOSSIP 0x1 | VENDOR 0x80 | FLIGHTMASTER 0x2000 | INNKEEPER 0x10000 |
--    BANKER 0x20000 | AUCTIONEER 0x200000 | STABLEMASTER 0x400000
-- ---------------------------------------------------------------------------------------------
UPDATE `creature_template` SET `npcflag`=65665 WHERE `entry`=239630;  -- GOSSIP|VENDOR|INNKEEPER (Innkeeper Jovia; vendor list below)
UPDATE `creature_template` SET `npcflag`=65665 WHERE `entry`=247804;  -- GOSSIP|VENDOR|INNKEEPER (Innkeeper Delaniel; vendor list below = Jovia's)
UPDATE `creature_template` SET `npcflag`=2097152 WHERE `entry` IN (239621,239625,239628,243111,243113,243114); -- AUCTIONEER
UPDATE `creature_template` SET `npcflag`=8193    WHERE `entry`=239639;  -- GOSSIP|FLIGHTMASTER (Skymaster Skyles)
UPDATE `creature_template` SET `npcflag`=131073  WHERE `entry`=239664;  -- GOSSIP|BANKER (Ceera)
UPDATE `creature_template` SET `npcflag`=1       WHERE `entry` IN (239673,261304); -- GOSSIP (Magistrix Narinth, Archmage Celindra: portal trainers)
UPDATE `creature_template` SET `npcflag`=1       WHERE `entry`=240936;  -- GOSSIP (Guard Captain Goldblade)
UPDATE `creature_template` SET `npcflag`=1       WHERE `entry`=248629;  -- GOSSIP (General Amias Bellamy)
UPDATE `creature_template` SET `npcflag`=4194304 WHERE `entry`=251062;  -- STABLEMASTER (Rugged Stablehand)
UPDATE `creature_template` SET `npcflag`=129     WHERE `entry`=264056;  -- GOSSIP|VENDOR (Disguised Decor Duel Vendor; 12-item decor list below)
UPDATE `creature_template` SET `subname`='Stable Master' WHERE `entry`=251062 AND `subname` IS NULL;

-- ---------------------------------------------------------------------------------------------
-- 3. Gossip content (mined from stefalwow 2026_06_26_01_custom_sniffs.sql, build 66263)
-- ---------------------------------------------------------------------------------------------
DELETE FROM `creature_template_gossip` WHERE (`CreatureID`=239630 AND `MenuID`=38471) OR (`CreatureID`=239639 AND `MenuID`=38475) OR (`CreatureID`=261304 AND `MenuID`=42681) OR (`CreatureID`=239673 AND `MenuID`=38477) OR (`CreatureID`=239664 AND `MenuID`=38476) OR (`CreatureID`=248629 AND `MenuID`=40066) OR (`CreatureID`=240936 AND `MenuID`=38604) OR (`CreatureID`=235787 AND `MenuID`=38452);
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(239630,38471,66263), -- Innkeeper Jovia
(239639,38475,66263), -- Skymaster Skyles
(261304,42681,66263), -- Archmage Celindra
(239673,38477,66263), -- Magistrix Narinth
(239664,38476,66263), -- Ceera
(248629,40066,66263), -- General Amias Bellamy
(240936,38604,66263), -- Guard Captain Goldblade
(235787,38452,66263); -- Lor'themar Theron

DELETE FROM `gossip_menu` WHERE (`MenuID`=38471 AND `TextID`=8618) OR (`MenuID`=38475 AND `TextID`=7778) OR (`MenuID`=42681 AND `TextID`=30684) OR (`MenuID`=38477 AND `TextID`=5879) OR (`MenuID`=38476 AND `TextID`=9564) OR (`MenuID`=40066 AND `TextID`=237567) OR (`MenuID`=38604 AND `TextID`=237343) OR (`MenuID`=38452 AND `TextID`=237865);
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES
(38471,8618,66263),    -- 239630 Innkeeper Jovia
(38475,7778,66263),    -- 239639 Skymaster Skyles
(42681,30684,66263),   -- 261304 Archmage Celindra
(38477,5879,66263),    -- 239673 Magistrix Narinth
(38476,9564,66263),    -- 239664 Ceera
(40066,237567,66263),  -- 248629 General Amias Bellamy
(38604,237343,66263),  -- 240936 Guard Captain Goldblade
(38452,237865,66263);  -- 235787 Lor'themar Theron

-- npc_text 8618/7778/30684/5879/9564 already ship in this world DB; only the three hub texts are new.
DELETE FROM `npc_text` WHERE `ID` IN (237343,237567,237865);
INSERT INTO `npc_text` (`ID`,`Probability0`,`Probability1`,`Probability2`,`Probability3`,`Probability4`,`Probability5`,`Probability6`,`Probability7`,`BroadcastTextID0`,`BroadcastTextID1`,`BroadcastTextID2`,`BroadcastTextID3`,`BroadcastTextID4`,`BroadcastTextID5`,`BroadcastTextID6`,`BroadcastTextID7`,`VerifiedBuild`) VALUES
(237343,1,0,0,0,0,0,0,0,285778,0,0,0,0,0,0,0,66263), -- 240936 Guard Captain Goldblade
(237567,1,0,0,0,0,0,0,0,294564,0,0,0,0,0,0,0,66263), -- 248629 General Amias Bellamy
(237865,1,0,0,0,0,0,0,0,283845,0,0,0,0,0,0,0,66263); -- 235787 Lor'themar Theron

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38452,38471,38475,38476,38477,38604,40066,42681);
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(38452,132632,1,0,'|cFFFF0000<Skip conversation>|r I expect you\'ll sort things out.',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38477,132678,1,0,'Lor\'themar has allowed us to stay in the city for the time being. We\'ll need access to your portals.',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(40066,135224,0,0,'<Offer greeting.>',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38471,132667,1,1,'Let me browse your goods.',2823,0,0,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38471,132668,0,5,'Bind your hearthstone to this inn.',2822,0,0,0,0,58723,0,0,NULL,0,NULL,NULL,66263),
(38471,132666,2,0,'Lor\'themar has allowed us to stay for now. We\'ll need lodging.',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38452,132633,0,0,'<Listen to the discussion.>',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38476,132676,1,0,'Lor\'themar has requested that we be allowed to use your services.',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38475,132674,1,0,'Lor\'themar has requested that we be allowed to use your dragonhawks for travel.',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38475,132675,0,2,'Show me where I can fly.',12271,0,0,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38476,132677,0,6,'I would like to check my deposit box.',3398,0,0,0,0,NULL,0,0,NULL,0,NULL,NULL,66263),
(38604,132828,0,0,'The Alliance will be staying here slightly longer than expected.',0,0,1,0,0,NULL,0,0,NULL,0,NULL,NULL,66263);

-- ---------------------------------------------------------------------------------------------
-- 4. npc_vendor - Innkeeper Jovia (owner-supplied reference: wowhead npc=239630; list from the
--    build-66263 sniff, corroborated by the owner's wowhead Sells paste) and Innkeeper Delaniel
--    (wowhead live: the same 11 items, same slots/prices).
-- ---------------------------------------------------------------------------------------------
DELETE FROM `npc_vendor` WHERE `entry`=239630;
INSERT INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`ExtendedCost`,`type`,`PlayerConditionID`,`IgnoreFiltering`,`VerifiedBuild`) VALUES
(239630,1,260254,0,0,1,0,0,66263),  -- Kale'thas Sunsalad
(239630,2,260255,0,0,1,0,0,66263),  -- Managi Roll
(239630,3,260258,0,0,1,0,0,66263),  -- Purified Cordial
(239630,4,260259,0,0,1,0,0,66263),  -- Everspring Water
(239630,5,260256,0,0,1,0,0,66263),  -- Luxurious Omelette
(239630,6,260257,0,0,1,0,0,66263),  -- Ghostlands Pepper
(239630,7,260260,0,0,1,0,0,66263),  -- Springrunner Sparkling
(239630,8,260261,0,0,1,0,0,66263),  -- Bloom Nectar
(239630,9,260262,0,0,1,0,0,66263),  -- Fairbreeze Feast
(239630,10,260263,0,0,1,0,0,66263), -- Silvermoon Soiree Spread
(239630,11,260264,0,0,1,0,0,66263); -- Quel'Danas Rations

DELETE FROM `npc_vendor` WHERE `entry`=247804;
INSERT INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`ExtendedCost`,`type`,`PlayerConditionID`,`IgnoreFiltering`,`VerifiedBuild`) VALUES
(247804,1,260254,0,0,1,0,0,66263),  -- Kale'thas Sunsalad
(247804,2,260255,0,0,1,0,0,66263),  -- Managi Roll
(247804,3,260258,0,0,1,0,0,66263),  -- Purified Cordial
(247804,4,260259,0,0,1,0,0,66263),  -- Everspring Water
(247804,5,260256,0,0,1,0,0,66263),  -- Luxurious Omelette
(247804,6,260257,0,0,1,0,0,66263),  -- Ghostlands Pepper
(247804,7,260260,0,0,1,0,0,66263),  -- Springrunner Sparkling
(247804,8,260261,0,0,1,0,0,66263),  -- Bloom Nectar
(247804,9,260262,0,0,1,0,0,66263),  -- Fairbreeze Feast
(247804,10,260263,0,0,1,0,0,66263), -- Silvermoon Soiree Spread
(247804,11,260264,0,0,1,0,0,66263); -- Quel'Danas Rations

DELETE FROM `npc_vendor` WHERE `entry`=264056;
INSERT INTO `npc_vendor` (`entry`,`slot`,`item`,`maxcount`,`ExtendedCost`,`type`,`PlayerConditionID`,`IgnoreFiltering`,`VerifiedBuild`) VALUES
(264056,1,268457,0,0,1,0,0,66198),
(264056,2,269613,0,0,1,0,0,66198),
(264056,3,269614,0,0,1,0,0,66198),
(264056,4,269636,0,0,1,0,0,66198),
(264056,5,269641,0,0,1,0,0,66198),
(264056,6,271162,0,0,1,0,0,66198),
(264056,7,272441,0,0,1,0,0,66198),
(264056,8,272442,0,0,1,0,0,66198),
(264056,9,272443,0,0,1,0,0,66198),
(264056,10,272444,0,0,1,0,0,66198),
(264056,11,272445,0,0,1,0,0,66198),
(264056,12,272446,0,0,1,0,0,66198);
-- Disguised Decor Duel Vendor: 12 decor items (wowhead live, Source = the NPC, Decor).  These items
-- carry BuyPrice 0 in the client DB2 and npc_vendor has no price column, so they sell at the item's own
-- BuyPrice = 0 (free); the retail cost is a currency/gold this schema cannot express.  No ExtendedCost
-- is invented.
-- 4. npc_vendor - Innkeeper Jovia (owner-supplied reference: wowhead npc=239630; list from the
--    build-66263 sniff, corroborated by the owner's wowhead Sells paste), Innkeeper Delaniel
--    (wowhead live: the same 11 items, same slots/prices) and the Disguised Decor Duel Vendor
--    (wowhead live: 12 decor items).
