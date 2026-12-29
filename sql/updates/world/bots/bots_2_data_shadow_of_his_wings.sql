-- The Shadow of His Wings (65691), The Waking Shores: the two objects beside the cave floor that strengthen the player
-- against Cygenoth. Twilight Strength 381397 casts Twilight Aegis 388343 (all stats +5%, maximum health -10%), Fate
-- Barrier 381281 casts 387854 (30% chance when hit to gain an absorb shield, at most every 15 s), both on the user.

DELETE FROM `gameobject` WHERE `guid` IN (99816673, 99816674);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99816673, 381397, 2444, 2889.82, 1862.14, 110.438, 0, 0, 1, 60, 255, 1),
(99816674, 381281, 2444, 2903.77, 1893.99, 111.415, 6.27753, -0.00282669, 0.999996, 60, 255, 1);

-- The leader of the Worldbreakers changes with the quest. Its reward spell 369041 removes phase 18154, Cygenoth's, and
-- Doventhal the Chosen is the leader who follows (Same as the Old Boss 65840: "It is time for a new leader"). So
-- Cygenoth is there until the quest is rewarded, and Doventhal, on the ledge above him, from then on.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (186118, 186163);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 186118, 0, 0, 47, 0, 65691, 64, 0, '', 1, 'Cygenoth is seen until quest 65691 is rewarded'),
(32, 5, 186163, 0, 0, 47, 0, 65691, 64, 0, '', 0, 'Doventhal the Chosen is seen once quest 65691 is rewarded');

-- Each player on the quest gets a Cygenoth of his own (npc_cygenoth): the spawn stays for everyone else, and near it the player
-- meets a personal clone, with a short dialogue before the fight. Ayasanth 186135 and Ingot 196349 (the entries without a quest or
-- gossip flag) come along from the quest's accept and fight beside the player, seen by that player only.
-- The spawn itself, killed by a player who is not on the quest, is back 35 s after its death.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 186118 AND `source_type` = 0;
UPDATE `creature_template` SET `ScriptName` = 'npc_cygenoth' WHERE `entry` = 186118;
UPDATE `creature_template` SET `ScriptName` = 'npc_shadow_of_his_wings_companion' WHERE `entry` IN (186135, 196349);

DELETE FROM `quest_template_addon` WHERE `ID` = 65691;
INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(65691, 'quest_the_shadow_of_his_wings');

-- Heard by the player on the quest only (TextRange 5). The speaker of broadcast text 216466 is an estimate.
DELETE FROM `creature_text` WHERE `CreatureID` IN (186118, 186135);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(186118, 0, 0, 'Silence!', 14, 0, 100, 216460, 5, 'Cygenoth - binds Ayasanth and attacks'),
(186118, 1, 0, 'The Earthwarder will not stand for this. Witness the powers he has gifted me!', 12, 0, 100, 0, 5, 'Cygenoth - at 15% health'),
(186135, 0, 0, 'Enough of this charade, Cygenoth. Deathwing is dead, and no cult can--', 12, 0, 100, 216459, 5, 'Ayasanth - to Cygenoth'),
(186135, 1, 0, 'So he was Twilight\'s Hammer all along. One of the last.', 12, 0, 100, 216466, 5, 'Ayasanth - Cygenoth is dead');
