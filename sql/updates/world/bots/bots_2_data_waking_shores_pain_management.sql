-- Pain Management (70240): The Waking Shores, Life Pools near Bathoras.
-- SPELL_EFFECT_LOOT tables, keyed by the effect's MiscValue:
-- Filling Vial (385010) -> Filled Life Pools Vial, Kill Credit: Shallowlily (388891) -> Blooming Shallowlily,
-- Kill Credit: Coneflower (388890) -> Milky Snapflower.
-- Near Garden Water (385018), the Filling Vial (385010) caster aura, held inside Ruby Life Pools (13728)
-- while Pain Management is incomplete.
-- Blooming Shallowlily (380575) and Milky Snapflower (380576) spawns.
-- Components given to Bathoras (194918): the never-spawned credit creature the hand-in names.
-- Bathoras (194805): the component hand-in gossip gives the Components credit and the Medicative Potion.
-- Duroz Scaletaker (194800) ends Pain Management and needs the quest giver flag.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=29106 AND `SourceEntry` IN (0, 1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 29106, 0, 0, 0, 47, 0, 70239, 8, 0, '', 'Bathoras - option 106935 while quest 70239 is incomplete'),
(15, 29106, 1, 0, 0, 47, 0, 70240, 8, 0, '', 'Bathoras - show the hand-in option only while Pain Management is taken'),
(15, 29106, 1, 0, 0, 48, 0, 430268, 0, 0, '', 'Bathoras - show the hand-in option only while Components given to Bathoras has no progress');

DELETE FROM `creature_template` WHERE `entry`=194918;
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `unit_class`, `unit_flags2`, `type`, `flags_extra`) VALUES
(194918, 'Components given to Bathoras', 35, 1, 2048, 7, 128);
UPDATE `creature_template` SET `faction`=3276, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=194805;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=194805;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(194805, 29106);

DELETE FROM `gameobject` WHERE `guid` IN (99470001, 99470002, 99470003, 99470004, 99470005, 99470006, 99470007, 99470008, 99470009, 99470010, 99470011, 99470012, 99470013, 99470014, 99470015, 99470016, 99470017, 99470018, 99470019);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470001, 380575, 2444, 1941.39, 190.765, 91.628, 2.53649, -0.954579, -0.297957, 300, 255, 1),
(99470002, 380575, 2444, 1932.51, 199.364, 91.628, 2.53649, -0.954579, -0.297957, 300, 255, 1),
(99470003, 380575, 2444, 1922.2, 194.555, 91.628, 3.51274, -0.982831, 0.18451, 300, 255, 1),
(99470004, 380575, 2444, 1908.49, 202.824, 91.628, 3.51274, -0.982831, 0.18451, 300, 255, 1),
(99470005, 380575, 2444, 1898.39, 193.178, 91.628, 6.2153, -0.0339384, 0.999424, 300, 255, 1),
(99470006, 380575, 2444, 1947.69, 172.565, 91.628, 5.94198, -0.169778, 0.985482, 300, 255, 1),
(99470007, 380575, 2444, 1953.64, 164.48, 91.628, 4.64371, -0.730965, 0.682414, 300, 255, 1),
(99470008, 380575, 2444, 1949.96, 153.77, 91.628, 4.64371, -0.730965, 0.682414, 300, 255, 1),
(99470009, 380575, 2444, 1942.66, 144.207, 91.628, 4.64371, -0.730965, 0.682414, 300, 255, 1),
(99470010, 380575, 2444, 1941.8, 130.348, 91.628, 4.64371, -0.730965, 0.682414, 300, 255, 1),
(99470011, 380576, 2444, 1941.93, 121.99, 91.8535, 1.73931, -0.764107, -0.64509, 300, 255, 1),
(99470012, 380576, 2444, 1950.31, 129.774, 92.5441, 1.04188, -0.497695, -0.867352, 300, 255, 1),
(99470013, 380576, 2444, 1960.89, 172.203, 93.0518, 0.912287, -0.440489, -0.897758, 300, 255, 1),
(99470014, 380576, 2444, 1956.91, 191.886, 92.2159, 0.883227, -0.427399, -0.904063, 300, 255, 1),
(99470015, 380576, 2444, 1929.46, 211.236, 91.6793, 1.49191, -0.678674, -0.73444, 300, 255, 1),
(99470016, 380576, 2444, 1890.62, 203.277, 91.6731, 2.73677, -0.979584, -0.201033, 300, 255, 1),
(99470017, 380576, 2444, 1898.26, 184.705, 92.5131, 5.00578, -0.596153, 0.802871, 300, 255, 1),
(99470018, 380576, 2444, 1921.12, 183.897, 91.7256, 5.64667, -0.312913, 0.949782, 300, 255, 1),
(99470019, 380576, 2444, 1938.69, 164.023, 92.0264, 4.50156, -0.777584, 0.628779, 300, 255, 1);

DELETE FROM `gossip_menu` WHERE `MenuID`=29106;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(29106, 16777351);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=29106;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(29106, 106935, 0, 'This orc needs your help urgently. <Skip current conversation.>'),
(29106, 56408, 1, 'I have collected the ingredients for you.');

DELETE FROM `npc_text` WHERE `ID`=16777351;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777351, 1, 227932);

DELETE FROM `smart_scripts` WHERE `entryorguid`=194805 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(194805, 0, 0, 1, 62, 29106, 1, 33, 194918, 0, 7, 'Bathoras - On gossip option 1 of menu 29106 selected - Give kill credit Components given to Bathoras'),
(194805, 0, 1, 2, 61, 0, 0, 56, 200109, 1, 7, 'Bathoras - Linked - Add item Medicative Potion'),
(194805, 0, 2, 0, 61, 0, 0, 72, 0, 0, 7, 'Bathoras - Linked - Close gossip'),
(194805, 0, 3, 2, 62, 29106, 0, 33, 194889, 0, 7, 'Bathoras - On gossip option 0 of menu 29106 selected - credit 194889 (the walk with Duroz and Kolgar, 70239)');

DELETE FROM `spell_area` WHERE `spell`=385018;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `aura_spell`, `racemask`, `gender`, `quest_start_status`, `quest_end_status`) VALUES
(385018, 13728, 70240, 0, 0, 2, 8, 0);

DELETE FROM `spell_loot_template` WHERE `Entry` IN (112541, 112542, 112543);
INSERT INTO `spell_loot_template` (`Entry`, `ItemType`, `Item`, `Comment`) VALUES
(112541, 0, 198674, 'Filling Vial - Filled Life Pools Vial'),
(112542, 0, 198668, 'Kill Credit: Shallowlily - Blooming Shallowlily'),
(112543, 0, 198666, 'Kill Credit: Coneflower - Milky Snapflower');
