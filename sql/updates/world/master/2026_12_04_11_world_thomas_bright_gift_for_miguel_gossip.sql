-- Waking Shores, A Gift for Miguel 67100 (Thomas Bright 192574): "Speak to Thomas About Quality", kill credit 192586.
--
-- * Thomas had npcflag 2 (questgiver only) and no gossip menu, so his gossip could not be opened and nothing gave
--   192586. He gets the gossip flag and the sniffed menu chain of the LoreWalker TDB (coreretail6/TrinityCore,
--   RetailCoreTDP1207): menu 28453 option 55059 "What do you mean, "high quality"?" -> 28457 option 55062
--   "What do you want to give Miguel?" -> 28463 option 55066 "I will find these for you." -> 28464. The option ids
--   match Zygor's `|gossip 55059 / 55062 / 55066` for 67100/1. The menu texts are the mine's npc_text rows
--   16777330/16777332/16777333/16777334 (custom ids, their BroadcastTextIDs are retail).
-- * The quest option of the root menu is offered only while 429053 is still 0.
-- * The credit is given by picking 55066 (SmartAI gossip select on menu 28463 option 0), which then closes the
--   gossip. The mine's hello credit (row 2: 192586 on every gossip hello) is replaced by it.
-- * 67100 had a starter and no ender: Thomas Bright ends it (LoreWalker TDB creature_questender, Zygor
--   `turnin A Gift for Miguel##67100` at Thomas's point).

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` = 192574;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 192574;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(192574, 28453, 52301);

DELETE FROM `npc_text` WHERE `ID` IN (16777330, 16777332, 16777333, 16777334);
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`, `Probability6`, `Probability7`, `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`, `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(16777330, 1, 1, 0, 0, 0, 0, 0, 0, 223459, 223484, 0, 0, 0, 0, 0, 0, 48676),
(16777332, 1, 0, 0, 0, 0, 0, 0, 0, 223467, 0, 0, 0, 0, 0, 0, 0, 48676),
(16777333, 1, 0, 0, 0, 0, 0, 0, 0, 223588, 0, 0, 0, 0, 0, 0, 0, 48676),
(16777334, 1, 0, 0, 0, 0, 0, 0, 0, 223590, 0, 0, 0, 0, 0, 0, 0, 48676);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (28453, 28457, 28463, 28464);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(28453, 16777330, 52301),
(28457, 16777332, 52301),
(28463, 16777333, 52301),
(28464, 16777334, 52301);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (28453, 28457, 28463, 28464);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(28453, 55059, 2, 0, '|cFF0000FF(Quest)|r What do you mean, "high quality"?', 0, 0, 0, 28457, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 48001),
(28457, 55062, 0, 0, 'What do you want to give Miguel?', 0, 0, 0, 28463, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 48001),
(28463, 55066, 0, 0, 'I will find these for you.', 0, 0, 0, 28464, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 48001);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 28453 AND `SourceEntry` = 2;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 28453, 2, 0, 0, 48, 0, 429053, 0, 0, 0, 'Thomas Bright - "What do you mean, high quality?": A Gift for Miguel 67100 taken, Speak to Thomas About Quality still 0');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 192574 AND `source_type` = 0 AND `id` IN (2, 3, 4);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(192574, 0, 3, 4, 62, 0, 100, 0, 28463, 0, 0, 0, 0, 33, 192586, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Thomas Bright - On gossip option 55066 selected - Invoker kill credit Speak to Thomas About Quality 192586'),
(192574, 0, 4, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Thomas Bright - Linked - Close gossip');

DELETE FROM `creature_questender` WHERE `id` = 192574 AND `quest` = 67100;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(192574, 67100, 0);
