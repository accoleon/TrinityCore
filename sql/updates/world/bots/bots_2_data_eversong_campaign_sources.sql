-- Eversong Woods campaign: what credits the objectives of Following the Root (86643), Gods Before Us (86644), An Impasse (86646), Light Guide Us
-- (86648) and What's Left (86639). The Embossed Tablet is in bots_2_data_midnight_campaign_givers.sql, the two beasts of the riddle in
-- bots_2_data_woods_eversong_creatures.sql, the talk of Fractured (86650) in bots_2_data_silvermoon_hub_spawns.sql.
-- Places: the guides' points; heights from the navmesh and the floors. Gossip options: the guides' ids and texts.
-- 86644: matching the tiles in pairs is a puzzle of the client's scene; touching a tile is enough.
-- 86648: each officer is talked down once by a player, through the quest's own hidden objective of that officer; the eighth resolves the battle.
-- 86639: a survivor who is spoken to leaves for the runestone and another needs help there after 20 s; a slain Bloom Propagator counts as well.
-- Estimates: the number and places of the survivors, Vanatha's health and damage, the reach of the come-near credits and every respawn time.

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=240659;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=251863;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=251866;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=240666;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240710;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240711;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240709;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240708;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240707;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240697;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=236650;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240685;
UPDATE `creature_template_difficulty` SET `ContentTuningID`=3085, `HealthModifier`=3, `DamageModifier`=1 WHERE `Entry` IN (237386);
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258559;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258560;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258561;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258562;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258563;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258564;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258565;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=258566;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=240067;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=245599;
UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=240896;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (236650, 240067, 240659, 240666, 240685, 240697, 240707, 240708, 240709, 240710, 240711, 240896, 245599, 251863, 251866, 258559, 258560, 258561, 258562, 258563, 258564, 258565, 258566);

DELETE FROM `creature` WHERE `guid` BETWEEN 99997200 AND 99997399;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99997200, 240659, 0, 0, 6036, -5196, 215.04, 0, 60, 0, 0),
(99997201, 251863, 0, 0, 6052, -5093, 195.98, 0, 20, 0, 0),
(99997202, 251866, 0, 0, 6057.4, -5059.3, 195.98, 0, 20, 0, 0),
(99997203, 240666, 0, 0, 6072.5, -4964.5, 189.73, 0, 60, 0, 0),
(99997204, 240666, 0, 0, 6047.3, -4936.1, 189.61, 0, 60, 0, 0),
(99997205, 240710, 0, 0, 6044, -4924.1, 188.15, 0, 60, 0, 0),
(99997206, 240711, 0, 0, 6047.6, -4902.1, 188.15, 0, 60, 0, 0),
(99997207, 240709, 0, 0, 6046.1, -4912.7, 188.15, 0, 60, 0, 0),
(99997208, 240708, 0, 0, 6038.7, -4900.5, 188.15, 0, 60, 0, 0),
(99997209, 240707, 0, 0, 6030, -4899.1, 188.15, 0, 60, 0, 0),
(99997210, 240697, 0, 0, 6035, -4922.3, 188.15, 0, 60, 0, 0),
(99997211, 236650, 0, 0, 6026.1, -4920.6, 188.15, 0, 60, 0, 0),
(99997212, 240685, 0, 0, 6027.5, -4909.9, 188.15, 0, 60, 0, 0),
(99997213, 237386, 0, 0, 5970.9, -4940.4, 183.32, 4.7, 30, 0, 0),
(99997214, 258559, 0, 0, 5055.7, -5085.1, 109.59, 1.57, 60, 0, 0),
(99997215, 258560, 0, 0, 5053.8, -5117.1, 107.63, 1.57, 60, 0, 0),
(99997216, 258561, 0, 0, 5051.3, -5135, 109.48, 1.57, 60, 0, 0),
(99997217, 258562, 0, 0, 5051.3, -5149.1, 109.9, 1.57, 60, 0, 0),
(99997218, 258563, 0, 0, 5051.3, -5250.8, 121.73, 1.57, 60, 0, 0),
(99997219, 258564, 0, 0, 5051.3, -5278.1, 124.48, 1.57, 60, 0, 0),
(99997220, 258565, 0, 0, 5056.3, -5329.9, 124.6, 1.57, 60, 0, 0),
(99997221, 258566, 0, 0, 5056.9, -5410.9, 122.76, 1.57, 60, 0, 0),
(99997222, 240067, 0, 0, 6395, -5012, 175.75, 0.0, 20, 0, 0),
(99997223, 240067, 0, 0, 6388, -5003, 175.05, 1.1, 20, 0, 0),
(99997224, 240067, 0, 0, 6380, -5025, 174.95, 2.2, 20, 0, 0),
(99997225, 240067, 0, 0, 6392, -5020, 175.6, 3.3, 20, 0, 0),
(99997226, 240067, 0, 0, 6385, -5013, 174.3, 4.4, 20, 0, 0),
(99997227, 240067, 0, 0, 6372, -5030, 173.65, 5.5, 20, 0, 0),
(99997228, 240067, 0, 0, 6439, -4954, 172.95, 0.32, 20, 0, 0),
(99997229, 240067, 0, 0, 6445, -4950, 172.8, 1.42, 20, 0, 0),
(99997230, 240067, 0, 0, 6434, -4948, 172.85, 2.52, 20, 0, 0),
(99997231, 240067, 0, 0, 6442, -4940, 172.8, 3.62, 20, 0, 0),
(99997232, 240067, 0, 0, 6505, -5098, 178.35, 4.72, 20, 0, 0),
(99997233, 240067, 0, 0, 6510, -5094, 178.25, 5.82, 20, 0, 0),
(99997234, 240067, 0, 0, 6512, -5104, 178.25, 0.64, 20, 0, 0),
(99997235, 240067, 0, 0, 6490, -5060, 177.2, 1.74, 20, 0, 0),
(99997236, 240067, 0, 0, 6500, -4990, 173.75, 2.84, 20, 0, 0),
(99997237, 245599, 0, 0, 5055, -5459.4, 138.85, 0, 60, 0, 0),
(99997238, 240896, 0, 0, 5051.9, -5528.5, 166.79, 0, 60, 0, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (258559, 258560, 258561, 258562, 258563, 258564, 258565, 258566);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(258559, 10258559, 0),
(258560, 10258560, 0),
(258561, 10258561, 0),
(258562, 10258562, 0),
(258563, 10258563, 0),
(258564, 10258564, 0),
(258565, 10258565, 0),
(258566, 10258566, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10258559, 10258560, 10258561, 10258562, 10258563, 10258564, 10258565, 10258566);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10258559, 16777215, 0),
(10258560, 16777215, 0),
(10258561, 16777215, 0),
(10258562, 16777215, 0),
(10258563, 16777215, 0),
(10258564, 16777215, 0),
(10258565, 16777215, 0),
(10258566, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10258559, 10258560, 10258561, 10258562, 10258563, 10258564, 10258565, 10258566);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10258559, 137985, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258560, 137986, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258561, 137987, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258562, 137988, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258563, 137989, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258564, 137990, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258565, 137991, 0, 'Stop! The Amani are not the real threat here.', 1, 0),
(10258566, 137992, 0, 'Stop! The Amani are not the real threat here.', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (240659, 251863, 251866, 240666, 240710, 240711, 240709, 240708, 240707, 240697, 236650, 240685, 258559, 258560, 258561, 258562, 258563, 258564, 258565, 258566, 240067, 245599, 240896);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(240659, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 240659, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'Watha''nan Crypts - Every 1 s, players within 12 yd - Quest Credit'),
(251863, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Grimfire Totem - Clicked - Close Gossip'),
(251863, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 251873, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Grimfire Totem - Clicked - Quest Credit'),
(251863, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Grimfire Totem - Clicked - Despawn'),
(251866, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Stranglemist Totem - Clicked - Close Gossip'),
(251866, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 251873, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Stranglemist Totem - Clicked - Quest Credit'),
(251866, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Stranglemist Totem - Clicked - Despawn'),
(240666, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 240666, 0, 0, 0, 0, 0, 18, 10, 0, 0, 0, 0, 'The lower crypt - Every 1 s, players within 10 yd - Quest Credit'),
(240710, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240710, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(240711, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240711, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(240709, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240709, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(240708, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240708, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(240707, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240707, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(240697, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240697, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(236650, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(236650, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(240685, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Close Gossip'),
(240685, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 240667, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Carved Tile - Clicked - Quest Credit'),
(258559, 0, 0, 1, 62, 0, 10258559, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Farstrider - Option selected - Close Gossip'),
(258559, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Farstrider - Option selected - Quest Credit'),
(258559, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258526, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Farstrider - Option selected - This officer is dissuaded'),
(258559, 0, 3, 0, 62, 0, 10258559, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Farstrider - Option selected - The battle is resolved'),
(258560, 0, 0, 1, 62, 0, 10258560, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Spellbreaker - Option selected - Close Gossip'),
(258560, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Spellbreaker - Option selected - Quest Credit'),
(258560, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258528, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Spellbreaker - Option selected - This officer is dissuaded'),
(258560, 0, 3, 0, 62, 0, 10258560, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Spellbreaker - Option selected - The battle is resolved'),
(258561, 0, 0, 1, 62, 0, 10258561, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Arch Magister - Option selected - Close Gossip'),
(258561, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Arch Magister - Option selected - Quest Credit'),
(258561, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258529, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Arch Magister - Option selected - This officer is dissuaded'),
(258561, 0, 3, 0, 62, 0, 10258561, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Arch Magister - Option selected - The battle is resolved'),
(258562, 0, 0, 1, 62, 0, 10258562, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - Close Gossip'),
(258562, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - Quest Credit'),
(258562, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258530, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - This officer is dissuaded'),
(258562, 0, 3, 0, 62, 0, 10258562, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - The battle is resolved'),
(258563, 0, 0, 1, 62, 0, 10258563, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - Close Gossip'),
(258563, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - Quest Credit'),
(258563, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258531, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - This officer is dissuaded'),
(258563, 0, 3, 0, 62, 0, 10258563, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - The battle is resolved'),
(258564, 0, 0, 1, 62, 0, 10258564, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - Close Gossip'),
(258564, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - Quest Credit'),
(258564, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258532, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - This officer is dissuaded'),
(258564, 0, 3, 0, 62, 0, 10258564, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Blessed Lightbringer - Option selected - The battle is resolved'),
(258565, 0, 0, 1, 62, 0, 10258565, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Magister - Option selected - Close Gossip'),
(258565, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Magister - Option selected - Quest Credit'),
(258565, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258533, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Magister - Option selected - This officer is dissuaded'),
(258565, 0, 3, 0, 62, 0, 10258565, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Eversong Magister - Option selected - The battle is resolved'),
(258566, 0, 0, 1, 62, 0, 10258566, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - Close Gossip'),
(258566, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258300, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - Quest Credit'),
(258566, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258534, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - This officer is dissuaded'),
(258566, 0, 3, 0, 62, 0, 10258566, 0, 0, 0, 0, 33, 258301, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Veteran Blood Knight - Option selected - The battle is resolved'),
(240067, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Suncrown Survivor - Clicked - Close Gossip'),
(240067, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 239918, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Suncrown Survivor - Clicked - Quest Credit'),
(240067, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 500, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Suncrown Survivor - Clicked - Despawn'),
(245599, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 245599, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'Amani Pass - Every 1 s, players within 12 yd - Quest Credit'),
(240896, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 240896, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'The top of Amani Pass - Every 1 s, players within 12 yd - Quest Credit');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (251863, 251866, 240710, 240711, 240709, 240708, 240707, 240697, 236650, 240685, 240067);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258559 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=4 AND `SourceId`=0 AND `SourceEntry` IN (258559, 258560, 258561, 258562, 258563, 258564, 258565, 258566);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258560 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258561 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258562 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258563 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258564 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258565 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10258566 AND `SourceId`=0 AND `SourceEntry` IN (0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 251863, 0, 0, 47, 0, 86643, 8, 0, 0, 'Grimfire Totem - while the quest needs it'),
(22, 1, 251866, 0, 0, 47, 0, 86643, 8, 0, 0, 'Stranglemist Totem - while the quest needs it'),
(22, 1, 240710, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 240711, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 240709, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 240708, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 240707, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 240697, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 236650, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(22, 1, 240685, 0, 0, 47, 0, 86644, 8, 0, 0, 'Carved Tile - while the quest needs it'),
(15, 10258559, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Eversong Farstrider - option 0 while the quest needs it'),
(15, 10258559, 0, 0, 0, 48, 0, 469060, 0, 0, 0, 'Eversong Farstrider - option 0 while the quest needs it'),
(22, 4, 258559, 0, 0, 48, 0, 468986, 0, 8, 0, 'Eversong Farstrider - when all eight are dissuaded'),
(15, 10258560, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Eversong Spellbreaker - option 0 while the quest needs it'),
(15, 10258560, 0, 0, 0, 48, 0, 469061, 0, 0, 0, 'Eversong Spellbreaker - option 0 while the quest needs it'),
(22, 4, 258560, 0, 0, 48, 0, 468986, 0, 8, 0, 'Eversong Spellbreaker - when all eight are dissuaded'),
(15, 10258561, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Eversong Arch Magister - option 0 while the quest needs it'),
(15, 10258561, 0, 0, 0, 48, 0, 469062, 0, 0, 0, 'Eversong Arch Magister - option 0 while the quest needs it'),
(22, 4, 258561, 0, 0, 48, 0, 468986, 0, 8, 0, 'Eversong Arch Magister - when all eight are dissuaded'),
(15, 10258562, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Blessed Lightbringer - option 0 while the quest needs it'),
(15, 10258562, 0, 0, 0, 48, 0, 469063, 0, 0, 0, 'Blessed Lightbringer - option 0 while the quest needs it'),
(22, 4, 258562, 0, 0, 48, 0, 468986, 0, 8, 0, 'Blessed Lightbringer - when all eight are dissuaded'),
(15, 10258563, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Veteran Blood Knight - option 0 while the quest needs it'),
(15, 10258563, 0, 0, 0, 48, 0, 469064, 0, 0, 0, 'Veteran Blood Knight - option 0 while the quest needs it'),
(22, 4, 258563, 0, 0, 48, 0, 468986, 0, 8, 0, 'Veteran Blood Knight - when all eight are dissuaded'),
(15, 10258564, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Blessed Lightbringer - option 0 while the quest needs it'),
(15, 10258564, 0, 0, 0, 48, 0, 469065, 0, 0, 0, 'Blessed Lightbringer - option 0 while the quest needs it'),
(22, 4, 258564, 0, 0, 48, 0, 468986, 0, 8, 0, 'Blessed Lightbringer - when all eight are dissuaded'),
(15, 10258565, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Eversong Magister - option 0 while the quest needs it'),
(15, 10258565, 0, 0, 0, 48, 0, 469066, 0, 0, 0, 'Eversong Magister - option 0 while the quest needs it'),
(22, 4, 258565, 0, 0, 48, 0, 468986, 0, 8, 0, 'Eversong Magister - when all eight are dissuaded'),
(15, 10258566, 0, 0, 0, 47, 0, 86648, 8, 0, 0, 'Veteran Blood Knight - option 0 while the quest needs it'),
(15, 10258566, 0, 0, 0, 48, 0, 469067, 0, 0, 0, 'Veteran Blood Knight - option 0 while the quest needs it'),
(22, 4, 258566, 0, 0, 48, 0, 468986, 0, 8, 0, 'Veteran Blood Knight - when all eight are dissuaded'),
(22, 1, 240067, 0, 0, 47, 0, 86639, 8, 0, 0, 'Suncrown Survivor - while the quest needs it');
