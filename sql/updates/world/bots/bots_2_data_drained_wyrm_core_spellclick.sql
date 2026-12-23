-- The Drained Wyrm on the Silvermoon platform hands out the Cracked Wyrm Core through its spell click: the click
-- spell's SPELL_EFFECT_LOOT stores its spell_loot_template entry in the clicker's bags. The click is offered only
-- while the quest that needs the core is incomplete; the core drops only for a player on that quest.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=244466 AND `SourceEntry`=1237139;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 244466, 1237139, 0, 0, 47, 0, 90819, 8, 0, '', 'Spell click while the quest is incomplete');

DELETE FROM `creature` WHERE `guid`=99817731;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99817731, 244466, 8712.92, -4912.22, 18.98, 3.69835, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=244466;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=244466;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(244466, 1237139, 1);

DELETE FROM `spell_loot_template` WHERE `Entry`=133419;
INSERT INTO `spell_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(133419, 0, 244407, 1, 'Cracked Wyrm Core');
