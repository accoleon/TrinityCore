-- Den of Nalorakk (map 2825) traversal, docs/reference/den-of-nalorakk.md: hub Ethereal Pyre -> the dream (six offerings
-- gate The Hoardmonger) -> Sentinel of Winter -> the snow pyre back to the hub (Cave Door opens) -> Nalorakk's arena
-- (Loa Speaker Nanea's trial, Nalorakk defeated at 1% health, Chest of Proven Valor). Scripts in den_of_nalorakk.cpp,
-- instance_den_of_nalorakk.cpp and the boss files.
-- Ethereal Pyres: the hub pyre 616377 (gossip 40087) and the snow pyre 616428 (gossip 40088, the wing pyre's menu).
-- The offerings: Berry Bush 244941/245750, Barrel of Apples 245716 (4 spawns), Salmon Pool 245638/245698 (spellclick
-- 1239001 / 1239300 / 1239040 / 1239227, sniffed).
-- Conversations. Retail's conversation ids are not known (no sniff): private ids 921901-921910. Each starts at the
-- ConversationLine head the doc names; the core follows NextConversationLineID (its 16-bit value plus 65536 for these
-- lines), which gives the doc's chains 85403->85404, 85500->85501->85502, 85219->85220, 85313->85314,
-- 85315->85316->85317, 85318->85320. The actors are added by the script (ActorIdx order).
-- Zul'jarra at the hub pyre
-- Loa Speaker Nanea greets the party in the dream
-- Nanea: an offering gathered (300984)
-- Nanea: an offering gathered (300982)
-- Nanea: an offering gathered (300983)
-- Nanea: Offerings Acquired 6/6, the Hoardmonger
-- Nanea: The Hoardmonger killed
-- Nanea's spirit beside the snow pyre after the Sentinel of Winter
-- Nalorakk's arena: Zul'jarra, Nanea, Nalorakk
-- Loa Speaker Nanea killed: Nanea, Nalorakk
-- Zul'jarra 297847 "Dis must be de fire Lilaju spoke of."
-- Zul'jarra 297849 "Sit and we will start de ritual--but be ready..."
-- Nanea 297447
-- Nanea 297449
-- Nanea 297451
-- Nanea 300984 "Preparin' will help you in de trial ahead."
-- Nanea 300982 "Good. Resources will keep you alive."
-- Nanea 300983 "Well done. You just might survive."
-- Nanea 297472
-- Nanea 297474
-- Nanea 297478
-- Nanea 297485 "Impressive..."
-- Nanea 297487 "Come back to de fire. Your last trial awaits you."
-- Zul'jarra 297501
-- Nanea 297502 "Hold. Before ya face de loa, ya must face an' kill... me."
-- Nalorakk 297503
-- Nanea 297514 "Well done, Amani cub..."
-- Nalorakk 297520
-- Nalorakk's two lines after the trial are ConversationLines 84848 / 84955, but each is the second line of a chain
-- (84847 -> 84848, 84954 -> 84955) whose first line's text (296840 / 296882) no source shows: they are his texts.
-- Spawns no data source has (the doc's Open list); positions authored:
-- Loa Speaker Nanea in Nalorakk's arena - APPROXIMATE: halfway between Zul'jarra (4957.3, -4844.6) and Nalorakk
-- (5016.0, -4846.0) at the arena floor's z (theirs, -23.41), "in the middle" of video A 13:07-13:38 (frame a-787).
-- Nanea's spirit and the snow Ethereal Pyre - Zygor's exit link start (4583.8, -5181.0); z the ground there
-- (.go xyz x y: 52.18); the spirit 4.6 yd beside the pyre (video A 12:02, frame a-722).
-- Chest of Proven Valor - beside Nalorakk (video B 30:12-30:15), 9 yd in front of him, arena z.
-- Not in a Mythic Keystone run (difficulty 8), whose loot lies in the Challenger's Cache (mythic_plus_end_chest).
-- Spawn groups the instance spawns on a boss state (instance_spawn_groups bossStates 8 = 1 << DONE, flags 1 = activate):
-- 12190 the snow pyre and Nanea's spirit on Sentinel of Winter (boss 1) DONE, 12191 the chest on Nalorakk (boss 2) DONE.
-- Chest of Proven Valor 584540: chestPersonalLoot 135694 with DungeonEncounter 3209. Nalorakk is defeated, not killed,
-- so the chest is the loot source: Nalorakk's rows (creature_loot_template 246404) as its personal loot.

DELETE FROM `conversation_line_template` WHERE `Id` IN (85219, 85220, 85222, 85313, 85314, 85315, 85316, 85317, 85318, 85320, 85403, 85404, 85500, 85501, 85502, 89333, 89336, 89337);
INSERT INTO `conversation_line_template` (`Id`, `ActorIdx`) VALUES
(85219, 0),
(85220, 0),
(85222, 0),
(85313, 0),
(85314, 0),
(85315, 0),
(85316, 1),
(85317, 2),
(85318, 0),
(85320, 1),
(85403, 0),
(85404, 0),
(85500, 0),
(85501, 0),
(85502, 0),
(89333, 0),
(89336, 0),
(89337, 0);

DELETE FROM `conversation_template` WHERE `Id` IN (921901, 921902, 921903, 921904, 921905, 921906, 921907, 921908, 921909, 921910);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`) VALUES
(921901, 85403),
(921902, 85500),
(921903, 89337),
(921904, 89333),
(921905, 89336),
(921906, 85219),
(921907, 85222),
(921908, 85313),
(921909, 85315),
(921910, 85318);

DELETE FROM `creature` WHERE `guid` IN (12190001, 12190002);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(12190001, 244889, 2825, 16368, 16640, '1,2,8,23,205', 4986, -4845.5, -23.41, 3.14159, 86400),
(12190002, 244889, 2825, 16368, 16390, '1,2,8,23,205', 4587, -5185.5, 52.18, 2.3, 7200);

UPDATE `creature_template` SET `unit_flags3`=16777216, `ScriptName`='npc_den_of_nalorakk_offering' WHERE `entry` IN (244941, 245638, 245698, 245750);
UPDATE `creature_template` SET `unit_flags3`=16809984, `ScriptName`='npc_den_of_nalorakk_offering' WHERE `entry`=245716;

DELETE FROM `creature_text` WHERE `CreatureID`=246404;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(246404, 0, 0, 'The last trial is at hand. Ready to test your strength and face my claws?', 14, 100, 296841, 'Nalorakk - trial passed'),
(246404, 1, 0, 'Well done. Your strength rivals mine. The dream... ends.', 12, 100, 296883, 'Nalorakk - defeated');

DELETE FROM `gameobject` WHERE `guid` IN (12190000, 12190001);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(12190000, 616428, 2825, 16368, 16390, '1,2,8,23,205', 4583.8, -5181, 52.18, 1, 7200, 255, 1),
(12190001, 584540, 2825, 16368, 16640, '1,2,23,205', 5007, -4845.8, -23.41, 1, 86400, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry`=135694;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `GroupId`, `Comment`) VALUES
(135694, 0, 250229, 0, 1, 'Chest of Proven Valor - Nalorakk - Idol of the War Loa (Trinket)'),
(135694, 0, 251156, 0, 1, 'Chest of Proven Valor - Nalorakk - Fallen Speaker\'s Staff (Two-Hand)'),
(135694, 0, 251158, 0, 1, 'Chest of Proven Valor - Nalorakk - Nalorakk\'s Nightmare (Head)'),
(135694, 0, 251159, 0, 1, 'Chest of Proven Valor - Nalorakk - War Trial Vestments (Chest)'),
(135694, 0, 251160, 0, 1, 'Chest of Proven Valor - Nalorakk - Forest Dream Leg-guards (Legs)'),
(135694, 0, 251173, 0, 1, 'Chest of Proven Valor - Nalorakk - Yoke of the Charging Bear (Neck)'),
(135694, 0, 251214, 0, 1, 'Chest of Proven Valor - Nalorakk - Bonds of the Hash\'ura (Hands)'),
(135694, 0, 256737, 5, 0, 'Chest of Proven Valor - Nalorakk - Formula: Enchant Chest - Mark of Nalorakk (JournalEncounterItem Flags 4, assumed 5%)'),
(135694, 0, 264332, 5, 0, 'Chest of Proven Valor - Nalorakk - Amani Ritual Altar (JournalEncounterItem Flags 4, assumed 5%)');

UPDATE `gameobject_template` SET `ScriptName`='go_den_of_nalorakk_ethereal_pyre' WHERE `entry` IN (616377, 616428);

DELETE FROM `instance_spawn_groups` WHERE `instanceMapId`=2825 AND `bossStates`=8 AND (`bossStateId`, `spawnGroupId`) IN ((1, 12190), (2, 12191));
INSERT INTO `instance_spawn_groups` (`instanceMapId`, `bossStateId`, `bossStates`, `spawnGroupId`, `flags`) VALUES
(2825, 1, 8, 12190, 1),
(2825, 2, 8, 12191, 1);

DELETE FROM `spawn_group` WHERE `groupId` IN (12190, 12191);
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(12190, 0, 12190002),
(12190, 1, 12190000),
(12191, 1, 12190001);

DELETE FROM `spawn_group_template` WHERE `groupId` IN (12190, 12191);
INSERT INTO `spawn_group_template` (`groupId`, `groupName`, `groupFlags`) VALUES
(12190, 'Den of Nalorakk - snow Ethereal Pyre and Loa Speaker Nanea\'s spirit (Sentinel of Winter done)', 4),
(12191, 'Den of Nalorakk - Chest of Proven Valor (Nalorakk done)', 4);

-- Gather Berries: the cast's end gathers the clicked Berry Bush.
DELETE FROM `spell_script_names` WHERE `spell_id`=1239001;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1239001, 'spell_den_of_nalorakk_gather_berries');
