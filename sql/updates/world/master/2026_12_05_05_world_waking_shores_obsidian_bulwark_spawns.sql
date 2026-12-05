-- The Waking Shores, Obsidian Bulwark and the quests that follow it: the quest givers and talk targets the
-- Waking Shores story reaches there have no spawn within 60 yd of their quest point in this tree. The spawns
-- come from the LoreWalker TDB (creature 40143037, 40143034, 705404, 40143093, 40143094, 40143198, 40143200,
-- 705213, 720170), positions and orientations as in the source rows.
--
-- Adapted, not copied:
--   the guids are 99467000-99467008, a block no other migration uses;
--   Scalecommander Emberthal and Wrathion are phase 20362 in the source, which no phase_area row here
--   activates; they are phase 0 like the rest of the Obsidian Bulwark camp;
--   Baskilan keeps the source's display 107214 (index 1 of its creature_template_model);
--   VerifiedBuild 0.
DELETE FROM `creature` WHERE `guid` BETWEEN 99467000 AND 99467008;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99467000,192795,2444,13644,13739,'0',0,0,0,-1,0,0,1820.01,1268.67,187.967,4.1417,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),     -- Scalecommander Emberthal
(99467001,186274,2444,13644,13739,'0',0,0,0,-1,0,0,1816.87,1268.82,187.966,5.222,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),      -- Wrathion
(99467002,186331,2444,13644,13739,'0',0,0,0,-1,0,1,1851.51,1270.93,188.296,4.30955,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),    -- Fao the Relentless
(99467003,186493,2444,13644,13739,'0',0,0,0,-1,0,1,1809.17,1233.37,187.897,4.33148,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),    -- Forgemaster Bazentus
(99467004,187466,2444,13644,0,'0',0,0,0,-1,0,1,1787.13,1168.07,210.942,2.10332,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),        -- Archivist Edress
(99467005,188158,2444,0,0,'0',0,0,0,-1,107214,0,2253.75,2693.44,384.017,0.750442,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),       -- Baskilan
(99467006,193456,2444,0,0,'0',0,0,0,-1,0,1,2360.5,2661.29,383.664,1.91597,300,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),             -- Archivist Edress (Neltharus)
(99467007,191126,2444,13644,13727,'0',0,0,0,-1,0,1,1700.37,-247.177,333.471,3.46682,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0),   -- Ruby Shrineguard
(99467008,185878,2444,13644,13733,'0',0,0,0,-1,0,0,654.901,803.788,265.261,5.81855,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,0);     -- Ambassador Taurasza

-- Quest starters LoreWalker has and this tree lacks, for quests the Waking Shores story accepts from npcs
-- spawned at the quest point.
DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN ((186274,66078),(185904,66788),(185904,65791),(187290,65794),(187290,65795));
INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(186274,66078,0),   -- Wrathion: Sharp Practice
(185904,66788,0),   -- Egg-cited for the Future
(185904,65791,0),   -- Life-Binder on Duty
(187290,65794,0),   -- A Charge of Care
(187290,65795,0);   -- Next Steppes

-- Lessons from Our Past (72241): objective 431793 is kill credit 193938 for choosing gossip option 107399
-- "Tell me of the dracthyr's origins." of Scalecommander Emberthal's menu 30029.
DELETE FROM `creature_template_gossip` WHERE `CreatureID`=192795;
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(192795,30029,0);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=30029;
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(30029,107399,0,0,'Tell me of the dracthyr''s origins.',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0);

-- The option shows while Lessons from Our Past is in the quest log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=30029 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(15,30029,0,0,0,47,0,72241,8,0,0,0,0,'','Scalecommander Emberthal - show gossip option 107399 while quest 72241 is incomplete');

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=192795;
DELETE FROM `smart_scripts` WHERE `entryorguid`=192795 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(192795,0,0,1,62,0,100,0,30029,0,0,0,0,33,193938,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Scalecommander Emberthal - On gossip option 0 of menu 30029 selected - Give kill credit Kill Credit: Emberthal (193938)'),
(192795,0,1,0,61,0,100,0,0,0,0,0,0,72,0,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Scalecommander Emberthal - Linked - Close gossip');

-- A creature_template_gossip menu is loaded only with a gossip_menu row whose npc_text exists: the menus' texts
-- (LoreWalker npc_text, broadcast texts present in hotfixes.broadcast_text).
DELETE FROM `npc_text` WHERE `ID` IN (16777341,16777348,16777349,16777353);
INSERT INTO `npc_text` (`ID`,`Probability0`,`Probability1`,`Probability2`,`Probability3`,`Probability4`,`Probability5`,`Probability6`,`Probability7`,`BroadcastTextID0`,`BroadcastTextID1`,`BroadcastTextID2`,`BroadcastTextID3`,`BroadcastTextID4`,`BroadcastTextID5`,`BroadcastTextID6`,`BroadcastTextID7`,`VerifiedBuild`) VALUES
(16777341,1,0,0,0,0,0,0,0,223151,0,0,0,0,0,0,0,0),
(16777348,1,0,0,0,0,0,0,0,217993,0,0,0,0,0,0,0,0),
(16777349,1,0,0,0,0,0,0,0,218006,0,0,0,0,0,0,0,0),
(16777353,1,0,0,0,0,0,0,0,218018,0,0,0,0,0,0,0,0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (30029,28002,28008,28010);
INSERT INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES
(30029,16777341,0),
(28002,16777348,0),
(28008,16777349,0),
(28010,16777353,0);

-- Gossip and quest giver flags as LoreWalker has them on the NPCs above: a gossip option is offered only by a
-- creature with UNIT_NPC_FLAG_GOSSIP.
UPDATE `creature_template` SET `npcflag`=`npcflag`|3 WHERE `entry` IN (192795,185878,186331,187466,188158,191126,193456);

-- Best Plans and Intentions (66048): the consult options of Fao the Relentless, Forgemaster Bazentus and Archivist
-- Edress at the Obsidian Bulwark (menus 28010, 28008, 28002 from LoreWalker). Their follow-up menus 28168 and 28009
-- have no rows here, so the options open none.
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (186331,186493,187466);
INSERT INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES
(186331,28010,0),
(186493,28008,0),
(187466,28002,0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (28002,28008,28010);
INSERT INTO `gossip_menu_option` (`MenuID`,`GossipOptionID`,`OptionID`,`OptionNpc`,`OptionText`,`OptionBroadcastTextID`,`Language`,`Flags`,`ActionMenuID`,`ActionPoiID`,`GossipNpcOptionID`,`BoxCoded`,`BoxMoney`,`BoxText`,`BoxBroadcastTextID`,`SpellID`,`OverrideIconID`,`VerifiedBuild`) VALUES
(28002,55307,0,0,'What has your research found?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0),
(28008,55309,0,0,'Tell me about the weapons in the Citadel.',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0),
(28010,55311,0,0,'Might we review the battle plans?',0,0,0,0,0,NULL,0,0,'',0,NULL,NULL,0);

-- Fao the Relentless credits his own 66048 objective on gossip hello, as Bazentus and Edress do.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=186331;
DELETE FROM `smart_scripts` WHERE `entryorguid`=186331 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(186331,0,0,0,64,0,100,0,0,0,0,0,0,33,186331,0,0,0,0,0,7,0,0,0,0,0,0,0,0,'Fao the Relentless - On gossip hello - Give kill credit Fao the Relentless (186331)');
