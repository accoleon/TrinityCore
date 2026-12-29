-- Zul'Aman: what credits the objectives of Test of Conviction (86809), Curse Cleanse (87254), Required Repentance (87268), Denial Denied (87317),
-- Rescue from the Shadows (86660), Den of Nalorakk: Unforgiven (91958), Precious Trinkets (93734), Far from the Hinterlands (91406) and The Call of
-- the Void (94530). Lord Antenorian and the splinters of Blind the Bandits (88986) are in bots_2_data_zulaman_outdoor_creatures.sql.
-- Places: quest_poi_points and the guides' points; heights from the navmesh and the floors. Gossip options: the guides' ids and texts.
-- 86809: the jump's point hangs off the ledge; it reaches the ledge's edge, so a player who stands there or leaps is credited.
-- 87254, 87317: the two Warlord Akutus share one place; a player sees the second one while Denial Denied is in the log.
-- 94530: Umbric's Portal takes a player on the quest down into the tomb and back up; it takes him down again until Antenorian is dead.
-- Estimates: the number and places of the ghosts and the captives, the reach of the come-near credits and every respawn time.

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=245149;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=238063;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=246532;
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=246537;
UPDATE `creature_template` SET `npcflag`=3 WHERE `entry`=246537;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=237952;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=244565;
UPDATE `creature_template` SET `npcflag`=1 WHERE `entry`=236186;
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid`=616277;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceId`=1 AND `SourceEntry`=616277;
UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry` IN (555775, 555776, 555777);
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (236186, 237952, 238063, 240215, 244565, 245149, 246532, 246537, 256101);

DELETE FROM `creature` WHERE `guid` BETWEEN 99997400 AND 99997599;
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99997400, 245149, 0, 0, 3594, -8203, 768, 0, 60, 0, 0),
(99997401, 238063, 0, 0, 5357.8, -7261.9, 168.51, 3.1, 60, 0, 0),
(99997402, 246532, 0, 0, 5358.4, -7261.9, 168.51, 3.1, 60, 0, 0),
(99997403, 237952, 0, 0, 5236.1, -7261.9, 137.69, 0.0, 20, 0, 0),
(99997404, 237952, 0, 0, 5250, -7255, 138.94, 1.1, 20, 0, 0),
(99997405, 237952, 0, 0, 5248, -7270, 143.29, 2.2, 20, 0, 0),
(99997406, 237952, 0, 0, 5242, -7248, 138.35, 3.3, 20, 0, 0),
(99997407, 237952, 0, 0, 5226.7, -7265, 136.55, 4.4, 20, 0, 0),
(99997408, 237952, 0, 0, 5258.4, -7267.2, 150.5, 5.5, 20, 0, 0),
(99997409, 237952, 0, 0, 5270, -7280, 159.86, 0.32, 20, 0, 0),
(99997410, 237952, 0, 0, 5415.7, -7257.5, 206.6, 1.42, 20, 0, 0),
(99997411, 237952, 0, 0, 5400, -7270, 210.09, 2.52, 20, 0, 0),
(99997412, 237952, 0, 0, 5430, -7250, 207.98, 3.62, 20, 0, 0),
(99997413, 237952, 0, 0, 5410, -7285, 207.23, 4.72, 20, 0, 0),
(99997414, 237952, 0, 0, 5440, -7270, 206.82, 5.82, 20, 0, 0),
(99997415, 237952, 0, 0, 5450, -7255, 206.99, 0.64, 20, 0, 0),
(99997416, 237952, 0, 0, 5470, -7260, 206.46, 1.74, 20, 0, 0),
(99997417, 237952, 0, 0, 5400, -7250, 206.62, 2.84, 20, 0, 0),
(99997418, 237952, 0, 0, 5425, -7275, 206.13, 3.94, 20, 0, 0),
(99997419, 244565, 0, 0, 5971.2, -7143.8, 183.26, 0.0, 20, 0, 0),
(99997420, 244565, 0, 0, 6084.6, -7025.7, 194.29, 1.1, 20, 0, 0),
(99997421, 236186, 0, 0, 6093.7, -7011.3, 196.04, 2.2, 20, 0, 0),
(99997422, 244565, 0, 0, 6100, -7040, 195.75, 3.3, 20, 0, 0),
(99997423, 244565, 0, 0, 6070, -7050, 195.43, 4.4, 20, 0, 0),
(99997424, 236186, 0, 0, 6060, -7030, 195.76, 5.5, 20, 0, 0),
(99997425, 244565, 0, 0, 6075, -7005, 195.84, 0.32, 20, 0, 0),
(99997426, 244565, 0, 0, 6090, -7060, 195.75, 1.42, 20, 0, 0),
(99997427, 236186, 0, 0, 6110, -7085, 189.92, 2.52, 20, 0, 0),
(99997428, 244565, 0, 0, 6130, -7080, 189.4, 3.62, 20, 0, 0),
(99997429, 244565, 0, 0, 6030, -6990, 195.85, 4.72, 20, 0, 0),
(99997430, 236186, 0, 0, 6050, -6990, 195.83, 5.82, 20, 0, 0),
(99997431, 244565, 0, 0, 6040, -6970, 194.29, 0.64, 20, 0, 0),
(99997432, 244565, 0, 0, 6060, -6960, 194.29, 1.74, 20, 0, 0),
(99997433, 236186, 0, 0, 6080, -6980, 195.76, 2.84, 20, 0, 0),
(99997434, 244565, 0, 0, 6070, -6950, 195.77, 3.94, 20, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99944000 AND 99944099;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`) VALUES
(99944000, 9121600, 0, 3884.7, -7127.7, 335.44, 0, 0, 1, 60, 255, 1, '', NULL),
(99944001, 9121601, 0, 3885.3, -7106.2, 168.95, 0, 0, 1, 60, 255, 1, '', NULL);

DELETE FROM `creature_template` WHERE `entry` IN (259936, 259937);
INSERT INTO `creature_template` (`entry`, `name`, `faction`, `unit_class`, `type`) VALUES
(259936, 'Umbric''s Portal - entered', 35, 1, 10),
(259937, 'Umbric''s Portal - left', 35, 1, 10);

DELETE FROM `gameobject_template` WHERE `entry` IN (9121600, 9121601);
INSERT INTO `gameobject_template` (`entry`, `type`, `displayId`, `name`, `size`, `Data3`, `AIName`) VALUES
(9121600, 10, 42710, 'Umbric''s Portal', 0.5, 3000, 'SmartGameObjectAI'),
(9121601, 10, 42710, 'Umbric''s Portal', 0.5, 3000, 'SmartGameObjectAI');

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (238063, 246537, 240215);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(238063, 10238063, 0),
(246537, 10246537, 0),
(240215, 10240215, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (10238063, 10246537, 10240215);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10238063, 16777215, 0),
(10246537, 16777215, 0),
(10240215, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (10238063, 10246537, 10240215);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `ActionMenuID`) VALUES
(10238063, 134247, 0, 'Sij''ta said this will help you.', 1, 0),
(10246537, 135825, 0, '<Give Sij''ta the broken hexlord staff.>', 1, 0),
(10240215, 138171, 0, 'What is next?', 1, 0);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (245149, 238063, 246532, 246537, 237952, 244565, 236186, 240215, 256101);
DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (555775, 555777, 555776, 9121600, 9121601);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(245149, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 245149, 0, 0, 0, 0, 0, 18, 15, 0, 0, 0, 0, 'The leap off the temple - Every 1 s, players within 15 yd - Quest Credit'),
(238063, 0, 0, 1, 62, 0, 10238063, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Warlord Akutu - Option selected - Close Gossip'),
(238063, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 238063, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Warlord Akutu - Option selected - Quest Credit'),
(246532, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Warlord Akutu - Clicked - Close Gossip'),
(246532, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 246532, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Warlord Akutu - Clicked - Quest Credit'),
(246537, 0, 0, 1, 62, 0, 10246537, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Loa Speaker Sij''ta - Option selected - Close Gossip'),
(246537, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 246537, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Loa Speaker Sij''ta - Option selected - Quest Credit'),
(237952, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Forgetful Ghost - Clicked - Close Gossip'),
(237952, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 246465, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Forgetful Ghost - Clicked - Quest Credit'),
(237952, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 2000, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Forgetful Ghost - Clicked - Despawn'),
(244565, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Captured Witherbark - Clicked - Close Gossip'),
(244565, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 236186, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Captured Witherbark - Clicked - Quest Credit'),
(244565, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 2000, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Captured Witherbark - Clicked - Despawn'),
(236186, 0, 0, 1, 64, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Captured Witherbark Lynx - Clicked - Close Gossip'),
(236186, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 236186, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Captured Witherbark Lynx - Clicked - Quest Credit'),
(236186, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 2000, 20, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 'Captured Witherbark Lynx - Clicked - Despawn'),
(240215, 0, 0, 1, 62, 0, 10240215, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Zul''jarra - Option selected - Close Gossip'),
(240215, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 33, 258990, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Zul''jarra - Option selected - Quest Credit'),
(256101, 0, 0, 0, 60, 0, 0, 1000, 1000, 1000, 1000, 33, 256101, 0, 0, 0, 0, 0, 18, 12, 0, 0, 0, 0, 'Furgh - Every 1 s, players within 12 yd - Quest Credit'),
(555775, 1, 0, 0, 64, 0, 1, 0, 0, 0, 0, 33, 247583, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Wildhammer Trophy - Clicked - Quest Credit'),
(555777, 1, 0, 0, 64, 0, 1, 0, 0, 0, 0, 33, 247583, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Hinterlands Spear - Clicked - Quest Credit'),
(555776, 1, 0, 0, 64, 0, 1, 0, 0, 0, 0, 33, 247583, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Zun''watha Ritual Scroll - Clicked - Quest Credit'),
(9121600, 1, 0, 1, 64, 0, 1, 0, 0, 0, 0, 33, 259936, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Umbric''s Portal - Clicked - Quest Credit'),
(9121600, 1, 1, 2, 61, 0, 0, 0, 0, 0, 0, 33, 258209, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Umbric''s Portal - Clicked - The way down is taken'),
(9121600, 1, 2, 0, 61, 0, 0, 0, 0, 0, 0, 62, 0, 0, 0, 0, 0, 0, 7, 0, 3892, -7098, 168.95, 0.8, 'Umbric''s Portal - Clicked - Into the Tomb of Mun''jin'),
(9121601, 1, 0, 1, 64, 0, 1, 0, 0, 0, 0, 33, 259937, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 'Umbric''s Portal - Clicked - Quest Credit'),
(9121601, 1, 1, 0, 61, 0, 0, 0, 0, 0, 0, 62, 0, 0, 0, 0, 0, 0, 7, 0, 3881, -7116, 334.9, 3.9, 'Umbric''s Portal - Clicked - Back to the surface');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10238063 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceId`=0 AND `SourceEntry` IN (238063, 246532);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=0 AND `SourceEntry` IN (246532, 237952, 244565, 236186);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10246537 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=10240215 AND `SourceId`=0 AND `SourceEntry` IN (0);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceId`=1 AND `SourceEntry` IN (555775, 555777, 555776, 9121600);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 10238063, 0, 0, 0, 47, 0, 87254, 8, 0, 0, 'Warlord Akutu - option 0 while the quest needs it'),
(15, 10238063, 0, 0, 0, 48, 0, 462330, 0, 0, 0, 'Warlord Akutu - option 0 while the quest needs it'),
(15, 10238063, 0, 0, 0, 48, 0, 457728, 0, 1, 0, 'Warlord Akutu - option 0 once the liver is found'),
(32, 5, 238063, 0, 0, 47, 0, 87317, 10, 0, 1, 'Warlord Akutu - not while Denial Denied is in the log'),
(22, 1, 246532, 0, 0, 47, 0, 87317, 8, 0, 0, 'Warlord Akutu - while the quest needs it'),
(22, 1, 246532, 0, 0, 48, 0, 462327, 0, 0, 0, 'Warlord Akutu - while the quest needs it'),
(32, 5, 246532, 0, 0, 47, 0, 87317, 10, 0, 0, 'Warlord Akutu - while Denial Denied is in the log'),
(15, 10246537, 0, 0, 0, 47, 0, 87317, 8, 0, 0, 'Loa Speaker Sij''ta - option 0 while the quest needs it'),
(15, 10246537, 0, 0, 0, 48, 0, 462469, 0, 0, 0, 'Loa Speaker Sij''ta - option 0 while the quest needs it'),
(22, 1, 237952, 0, 0, 47, 0, 87268, 8, 0, 0, 'Forgetful Ghost - while the quest needs it'),
(22, 1, 244565, 0, 0, 47, 0, 86660, 8, 0, 0, 'Captured Witherbark - while the quest needs it'),
(22, 1, 236186, 0, 0, 47, 0, 86660, 8, 0, 0, 'Captured Witherbark Lynx - while the quest needs it'),
(15, 10240215, 0, 0, 0, 47, 0, 91958, 8, 0, 0, 'Zul''jarra - option 0 while the quest needs it'),
(15, 10240215, 0, 0, 0, 48, 0, 469289, 0, 0, 0, 'Zul''jarra - option 0 while the quest needs it'),
(22, 1, 555775, 1, 0, 47, 0, 91406, 8, 0, 0, 'Wildhammer Trophy - each find counts once'),
(22, 1, 555775, 1, 0, 48, 0, 462825, 0, 0, 0, 'Wildhammer Trophy - each find counts once'),
(22, 1, 555777, 1, 0, 47, 0, 91406, 8, 0, 0, 'Hinterlands Spear - each find counts once'),
(22, 1, 555777, 1, 0, 48, 0, 462827, 0, 0, 0, 'Hinterlands Spear - each find counts once'),
(22, 1, 555776, 1, 0, 47, 0, 91406, 8, 0, 0, 'Zun''watha Ritual Scroll - each find counts once'),
(22, 1, 555776, 1, 0, 48, 0, 462828, 0, 0, 0, 'Zun''watha Ritual Scroll - each find counts once'),
(22, 1, 9121600, 1, 0, 47, 0, 94530, 8, 0, 0, 'Umbric''s Portal - down while Antenorian lives'),
(22, 1, 9121600, 1, 0, 48, 0, 468951, 0, 0, 0, 'Umbric''s Portal - down while Antenorian lives');
