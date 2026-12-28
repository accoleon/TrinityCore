-- The Azure Span, The Cycle of the Sea 65850 (Kalecgos 189793): the Funeral Boat 189271 on the shore below Iskaara is clicked after
-- the talk with Brena 186480; the click casts the client's credit spell 372999 ("Boat pushed out to sea").
-- Source: the place is the quest's own map point for objective 427336 (quest_poi_points -4570 4060 2).
-- Not retail-accurate: Brena's walk and the ceremony after her gossip option 55314 are not played, and the boat stays on the
-- shore for the other players. Estimate: the facing, toward the sea.

DELETE FROM `creature` WHERE `guid`=99578010;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99578010, 189271, 2444, -4570, 4060, 2, 2.4, 300);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=189271;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=189271;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(189271, 372999, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=189271 AND `SourceEntry`=372999;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 189271, 372999, 0, 0, 48, 0, 427124, 0, 1, '', 'Funeral Boat - click once Brena was spoken to (65850)'),
(18, 189271, 372999, 0, 0, 48, 0, 427336, 0, 0, '', 'Funeral Boat - click while the boat is not pushed out (65850)');
