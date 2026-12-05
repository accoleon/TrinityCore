-- Pain Management (70240): The Waking Shores, Life Pools near Bathoras.

-- SPELL_EFFECT_LOOT tables, keyed by the effect's MiscValue:
-- Filling Vial (385010) -> Filled Life Pools Vial, Kill Credit: Shallowlily (388891) -> Blooming Shallowlily,
-- Kill Credit: Coneflower (388890) -> Milky Snapflower.
DELETE FROM `spell_loot_template` WHERE `Entry` IN (112541,112542,112543);
INSERT INTO `spell_loot_template` (`Entry`,`ItemType`,`Item`,`Chance`,`QuestRequired`,`LootMode`,`GroupId`,`MinCount`,`MaxCount`,`Comment`) VALUES
(112541,0,198674,100,0,1,0,1,1,'Filling Vial - Filled Life Pools Vial'),
(112542,0,198668,100,0,1,0,1,1,'Kill Credit: Shallowlily - Blooming Shallowlily'),
(112543,0,198666,100,0,1,0,1,1,'Kill Credit: Coneflower - Milky Snapflower');

-- Near Garden Water (385018), the Filling Vial (385010) caster aura, held inside Ruby Life Pools (13728)
-- while Pain Management is incomplete.
DELETE FROM `spell_area` WHERE `spell` = 385018 AND `area` = 13728;
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(385018,13728,70240,0,0,0,2,3,8,0);

-- Blooming Shallowlily (380575) and Milky Snapflower (380576) spawns.
SET @OGUID := 99470000;
DELETE FROM `gameobject` WHERE `guid` BETWEEN @OGUID+1 AND @OGUID+19;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@OGUID+1,380575,2444,0,0,'0',0,0,0,-1,1941.39,190.765,91.628,2.53649,0,0,-0.954579,-0.297957,300,255,1,'',NULL,0),
(@OGUID+2,380575,2444,0,0,'0',0,0,0,-1,1932.51,199.364,91.628,2.53649,0,0,-0.954579,-0.297957,300,255,1,'',NULL,0),
(@OGUID+3,380575,2444,0,0,'0',0,0,0,-1,1922.2,194.555,91.628,3.51274,0,0,-0.982831,0.18451,300,255,1,'',NULL,0),
(@OGUID+4,380575,2444,0,0,'0',0,0,0,-1,1908.49,202.824,91.628,3.51274,0,0,-0.982831,0.18451,300,255,1,'',NULL,0),
(@OGUID+5,380575,2444,0,0,'0',0,0,0,-1,1898.39,193.178,91.628,6.2153,0,0,-0.0339384,0.999424,300,255,1,'',NULL,0),
(@OGUID+6,380575,2444,0,0,'0',0,0,0,-1,1947.69,172.565,91.628,5.94198,0,0,-0.169778,0.985482,300,255,1,'',NULL,0),
(@OGUID+7,380575,2444,0,0,'0',0,0,0,-1,1953.64,164.48,91.628,4.64371,0,0,-0.730965,0.682414,300,255,1,'',NULL,0),
(@OGUID+8,380575,2444,0,0,'0',0,0,0,-1,1949.96,153.77,91.628,4.64371,0,0,-0.730965,0.682414,300,255,1,'',NULL,0),
(@OGUID+9,380575,2444,0,0,'0',0,0,0,-1,1942.66,144.207,91.628,4.64371,0,0,-0.730965,0.682414,300,255,1,'',NULL,0),
(@OGUID+10,380575,2444,0,0,'0',0,0,0,-1,1941.8,130.348,91.628,4.64371,0,0,-0.730965,0.682414,300,255,1,'',NULL,0),
(@OGUID+11,380576,2444,0,0,'0',0,0,0,-1,1941.93,121.99,91.8535,1.73931,0,0,-0.764107,-0.64509,300,255,1,'',NULL,0),
(@OGUID+12,380576,2444,0,0,'0',0,0,0,-1,1950.31,129.774,92.5441,1.04188,0,0,-0.497695,-0.867352,300,255,1,'',NULL,0),
(@OGUID+13,380576,2444,0,0,'0',0,0,0,-1,1960.89,172.203,93.0518,0.912287,0,0,-0.440489,-0.897758,300,255,1,'',NULL,0),
(@OGUID+14,380576,2444,0,0,'0',0,0,0,-1,1956.91,191.886,92.2159,0.883227,0,0,-0.427399,-0.904063,300,255,1,'',NULL,0),
(@OGUID+15,380576,2444,0,0,'0',0,0,0,-1,1929.46,211.236,91.6793,1.49191,0,0,-0.678674,-0.73444,300,255,1,'',NULL,0),
(@OGUID+16,380576,2444,0,0,'0',0,0,0,-1,1890.62,203.277,91.6731,2.73677,0,0,-0.979584,-0.201033,300,255,1,'',NULL,0),
(@OGUID+17,380576,2444,0,0,'0',0,0,0,-1,1898.26,184.705,92.5131,5.00578,0,0,-0.596153,0.802871,300,255,1,'',NULL,0),
(@OGUID+18,380576,2444,0,0,'0',0,0,0,-1,1921.12,183.897,91.7256,5.64667,0,0,-0.312913,0.949782,300,255,1,'',NULL,0),
(@OGUID+19,380576,2444,0,0,'0',0,0,0,-1,1938.69,164.023,92.0264,4.50156,0,0,-0.777584,0.628779,300,255,1,'',NULL,0);

-- Components given to Bathoras (194918): the never-spawned credit creature the hand-in names.
DELETE FROM `creature_template` WHERE `entry` = 194918;
INSERT INTO `creature_template` (`entry`,`name`,`faction`,`npcflag`,`unit_class`,`unit_flags`,`unit_flags2`,`type`,`flags_extra`,`VerifiedBuild`) VALUES
(194918,'Components given to Bathoras',35,0,1,0,2048,7,128,0);

-- Bathoras (194805): the component hand-in gossip gives the Components credit and the Medicative Potion.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 194805;
DELETE FROM `npc_text` WHERE `ID` = 16777351;
INSERT INTO `npc_text` (`ID`,`Probability0`,`Probability1`,`Probability2`,`Probability3`,`Probability4`,`Probability5`,`Probability6`,`Probability7`,`BroadcastTextID0`,`BroadcastTextID1`,`BroadcastTextID2`,`BroadcastTextID3`,`BroadcastTextID4`,`BroadcastTextID5`,`BroadcastTextID6`,`BroadcastTextID7`,`VerifiedBuild`) VALUES
(16777351,1,0,0,0,0,0,0,0,227932,0,0,0,0,0,0,0,0);
DELETE FROM `gossip_menu` WHERE `MenuID` = 29106 AND `TextID` = 16777351;
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES (29106,16777351,0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 29106 AND `OptionID` = 1;
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(29106,56408,1,0,'I have collected the ingredients for you.',0,0,0,0,0,NULL,0,0,NULL,0,NULL,NULL,0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 194805;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES (194805,29106,0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 29106 AND `SourceEntry` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,29106,1,0,0,48,0,430268,0,0,0,0,0,'','Bathoras - show the hand-in option only while Components given to Bathoras has no progress'),
(15,29106,1,0,0,47,0,70240,8,0,0,0,0,'','Bathoras - show the hand-in option only while Pain Management is taken');
DELETE FROM `smart_scripts` WHERE `entryorguid` = 194805 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_param1`,`event_param2`,`action_type`,`action_param1`,`action_param2`,`target_type`,`comment`) VALUES
(194805,0,0,1,62,29106,1,33,194918,0,7,'Bathoras - On gossip option 1 of menu 29106 selected - Give kill credit Components given to Bathoras'),
(194805,0,1,2,61,0,0,56,200109,1,7,'Bathoras - Linked - Add item Medicative Potion'),
(194805,0,2,0,61,0,0,72,0,0,7,'Bathoras - Linked - Close gossip');

-- Duroz Scaletaker (194800) ends Pain Management and needs the quest giver flag.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 194800;
