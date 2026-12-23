-- The Waking Shores, Obsidian Bulwark and the quests that follow it: the quest givers and talk targets the
-- Waking Shores story reaches there have no spawn within 60 yd of their quest point in this tree. The spawns
-- come from the LoreWalker TDB (creature 40143037, 40143034, 705404, 40143093, 40143094, 40143198, 40143200,
-- 705213, 720170), positions and orientations as in the source rows.
-- Adapted, not copied:
-- the guids are 99467000-99467008, a block no other migration uses;
-- Scalecommander Emberthal and Wrathion are phase 20362 in the source, which no phase_area row here
-- activates; they are phase 0 like the rest of the Obsidian Bulwark camp;
-- Baskilan keeps the source's display 107214 (index 1 of its creature_template_model);
-- VerifiedBuild 0.
-- Scalecommander Emberthal
-- Wrathion
-- Fao the Relentless
-- Forgemaster Bazentus
-- Archivist Edress
-- Baskilan
-- Archivist Edress (Neltharus)
-- Ruby Shrineguard
-- Ambassador Taurasza
-- Quest starters LoreWalker has and this tree lacks, for quests the Waking Shores story accepts from npcs
-- spawned at the quest point.
-- Wrathion: Sharp Practice
-- Egg-cited for the Future
-- Life-Binder on Duty
-- A Charge of Care
-- Next Steppes
-- Lessons from Our Past (72241): objective 431793 is kill credit 193938 for choosing gossip option 107399
-- "Tell me of the dracthyr's origins." of Scalecommander Emberthal's menu 30029.
-- The option shows while Lessons from Our Past is in the quest log and incomplete.
-- A creature_template_gossip menu is loaded only with a gossip_menu row whose npc_text exists: the menus' texts
-- (LoreWalker npc_text, broadcast texts present in hotfixes.broadcast_text).
-- Gossip and quest giver flags as LoreWalker has them on the NPCs above: a gossip option is offered only by a
-- creature with UNIT_NPC_FLAG_GOSSIP.
-- Best Plans and Intentions (66048): the consult options of Fao the Relentless, Forgemaster Bazentus and Archivist
-- Edress at the Obsidian Bulwark (menus 28010, 28008, 28002 from LoreWalker). Their follow-up menus 28168 and 28009
-- have no rows here, so the options open none.
-- Fao the Relentless credits his own 66048 objective on gossip hello, as Bazentus and Edress do.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=30029 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 30029, 0, 0, 0, 47, 0, 72241, 8, 0, '', 'Scalecommander Emberthal - show gossip option 107399 while quest 72241 is incomplete');

DELETE FROM `creature` WHERE `guid` IN (99467000, 99467001, 99467002, 99467003, 99467004, 99467005, 99467006, 99467007, 99467008);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99467000, 192795, 2444, 13644, 13739, 0, 0, 1820.01, 1268.67, 187.967, 4.1417, 300),
(99467001, 186274, 2444, 13644, 13739, 0, 0, 1816.87, 1268.82, 187.966, 5.222, 300),
(99467002, 186331, 2444, 13644, 13739, 0, 1, 1851.51, 1270.93, 188.296, 4.30955, 120),
(99467003, 186493, 2444, 13644, 13739, 0, 1, 1809.17, 1233.37, 187.897, 4.33148, 300),
(99467004, 187466, 2444, 13644, 0, 0, 1, 1787.13, 1168.07, 210.942, 2.10332, 300),
(99467005, 188158, 2444, 0, 0, 107214, 0, 2253.75, 2693.44, 384.017, 0.750442, 300),
(99467006, 193456, 2444, 0, 0, 0, 1, 2360.5, 2661.29, 383.664, 1.91597, 300),
(99467007, 191126, 2444, 13644, 13727, 0, 1, 1700.37, -247.177, 333.471, 3.46682, 120),
(99467008, 185878, 2444, 13644, 13733, 0, 0, 654.901, 803.788, 265.261, 5.81855, 120);

DELETE FROM `creature_queststarter` WHERE (`id`, `quest`) IN ((185904, 65791), (185904, 66788), (186274, 66078), (187290, 65794), (187290, 65795));
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(185904, 65791),
(185904, 66788),
(186274, 66078),
(187290, 65794),
(187290, 65795);

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry` IN (186331, 187466, 192795, 193456);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (186331, 186493, 187466, 192795);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(186331, 28010),
(186493, 28008),
(187466, 28002),
(192795, 30029);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (28002, 28008, 28010, 30029);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(28002, 16777348),
(28008, 16777349),
(28010, 16777353),
(30029, 16777341);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (28002, 28008, 28010, 30029);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `BoxText`) VALUES
(28002, 55307, 0, 'What has your research found?', ''),
(28008, 55309, 0, 'Tell me about the weapons in the Citadel.', ''),
(28010, 55311, 0, 'Might we review the battle plans?', ''),
(30029, 107399, 0, 'Tell me of the dracthyr\'s origins.', '');

DELETE FROM `npc_text` WHERE `ID` IN (16777341, 16777348, 16777349, 16777353);
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777341, 1, 223151),
(16777348, 1, 217993),
(16777349, 1, 218006),
(16777353, 1, 218018);

DELETE FROM `smart_scripts` WHERE `entryorguid`=192795 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(192795, 0, 0, 1, 62, 30029, 33, 193938, 7, 'Scalecommander Emberthal - On gossip option 0 of menu 30029 selected - Give kill credit Kill Credit: Emberthal (193938)'),
(192795, 0, 1, 0, 61, 0, 72, 0, 7, 'Scalecommander Emberthal - Linked - Close gossip');
