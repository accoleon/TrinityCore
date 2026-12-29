-- Quests of the Skyhorn.
-- 39318: Windmaster Julan's body (95403, menu 18894) gives its credit and the Windmaster's Totem (189182), whose extra action
-- button Suppressing Wind (189168) puts out the fires (95261); a fire burns again after 60 s and carries a visible flame.
-- 39387: Lasan Skyhorn (98773, menu 18944) performs the Skyhorn ritual at Thunder Totem: the players around him are credited
-- when it ends. 39456: the same for Navarrogg (99619, menu 18971) and the Stonedark ritual. The walk to the ritual is not
-- reproduced; the times are the length of the retail dialogue.

UPDATE `creature_template` SET `npcflag`=1, `unit_flags`=0, `unit_flags3`=0, `AIName`='SmartAI' WHERE `entry`=95403;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (95261);

UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry` IN (98773, 99619);

DELETE FROM `creature_template_addon` WHERE `entry`=95261;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(95261, '51195');

-- The totem works inside Skyhorn (area 7726) alone and is lost on leaving it: while the quest is incomplete it is back on every
-- return, and after a login.
DELETE FROM `spell_area` WHERE `spell`=189182;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`, `flags`, `quest_start_status`, `quest_end_status`) VALUES
(189182, 7726, 39318, 0, 0, 0, 2, 3, 8, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (95403, 98773, 99619);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(95403, 18894),
(98773, 18944),
(99619, 18971);

UPDATE `gossip_menu_option` SET `GossipOptionID`=44135 WHERE `MenuID`=18894 AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `GossipOptionID`=44839 WHERE `MenuID`=18944 AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `GossipOptionID`=44200 WHERE `MenuID`=18971 AND `OptionID`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (18894, 18944, 18971);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, 18894, 0, 0, 0, 47, 0, 39318, 8, 0, 'Windmaster Julan shows option 0 while quest 39318 is incomplete'),
(15, 18944, 0, 0, 0, 47, 0, 39387, 8, 0, 'Lasan Skyhorn shows option 0 while quest 39387 is incomplete'),
(15, 18971, 0, 0, 0, 47, 0, 39456, 8, 0, 'Navarrogg shows option 0 while quest 39456 is incomplete');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=189168;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(13, 1, 189168, 0, 0, 31, 0, 3, 95261, 0, 'Suppressing Wind targets Fire Stalker');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (95261, 95403, 98773, 99619);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(95261, 0, 0, 1, 8, 189168, 0, 0, 0, 0, 33, 95261, 0, 7, 0, 0, 'Fire Stalker - On hit by Suppressing Wind - Quest credit: Fires extinguished'),
(95261, 0, 1, 0, 61, 0, 0, 0, 0, 0, 41, 200, 60, 1, 0, 0, 'Fire Stalker - Linked - Despawn for 60 s'),
(95403, 0, 0, 1, 62, 18894, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Windmaster Julan - On gossip option 0 selected - Close gossip'),
(95403, 0, 1, 2, 61, 0, 0, 0, 0, 0, 33, 95403, 0, 7, 0, 0, 'Windmaster Julan - Linked - Quest credit: Find Windmaster Julan'),
(95403, 0, 2, 0, 61, 0, 0, 0, 0, 0, 134, 189182, 2, 7, 0, 0, 'Windmaster Julan - Linked - Give the Windmaster\'s Totem'),
(98773, 0, 0, 0, 64, 0, 0, 0, 0, 0, 153, 0, 0, 7, 0, 0, 'Lasan Skyhorn - On gossip opened - Quest credit: Meet Lasan at Thunder Totem'),
(98773, 0, 1, 2, 62, 18944, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Lasan Skyhorn - On gossip option 0 selected - Close gossip'),
(98773, 0, 2, 0, 61, 0, 0, 0, 0, 0, 80, 9877300, 0, 1, 0, 0, 'Lasan Skyhorn - Linked - Perform the ritual'),
(99619, 0, 0, 0, 64, 0, 0, 0, 0, 0, 153, 0, 0, 7, 0, 0, 'Navarrogg - On gossip opened - Quest credit: Meet Navarrogg at Thunder Totem'),
(99619, 0, 1, 2, 62, 18971, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Navarrogg - On gossip option 0 selected - Close gossip'),
(99619, 0, 2, 0, 61, 0, 0, 0, 0, 0, 80, 9961900, 0, 1, 0, 0, 'Navarrogg - Linked - Perform the ritual');

DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid` IN (9877300, 9961900);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(9877300, 9, 0, 0, 0, 48000, 48000, 0, 0, 0, 33, 98773, 0, 18, 150, 0, 'Lasan Skyhorn - Action list - Quest credit: Witness the Skyhorn Ritual'),
(9961900, 9, 0, 0, 0, 30000, 30000, 0, 0, 0, 33, 99619, 0, 18, 150, 0, 'Navarrogg - Action list - Quest credit: Witness the Stonedark Ritual');
