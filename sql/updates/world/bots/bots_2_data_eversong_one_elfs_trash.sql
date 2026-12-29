-- One Elf's Trash, Another Elf's Treasure (91494), Daggerspine Landing: the Discarded Wand (item 247593, Siphoning 1244510) draws
-- arcana from Captured Mana Wyrms (8 percent each), Daggerspine Infusers (12) and Arcane Cannisters (7).
-- Sources: quest_objectives (parts and weights); Siphoning removes Arcane Stasis 1244365 ("Immune, but caged by arcane magics...")
-- and Arcane Infused 1244355 from its target, the auras of the wyrm and the infuser; the cannister 557945 is opened by the lock
-- spell Siphoning 1244330 and casts its own credit 1244342; Zygor ("clicknpc Captured Mana Wyrm, fish in pink bubbles", "click
-- Arcane Cannister"); quest_poi_points (the landing's outline). The infuser's credit is in bots_2_data_woods_eversong_creatures.sql.
-- Siphoning takes only a target with aura 1244987 ("Dummy - Can Siphon", SpellAuraRestrictions).
-- Part 250067 (1 percent, "Arcane cannister vfx aura") has no source here: no data says what gives it.
-- Estimates: how many wyrms and cannisters there are and where inside the outline (z from the navmesh), the respawn times (a wyrm 30
-- seconds, a cannister 60).

DELETE FROM `creature` WHERE `guid` BETWEEN 99866100 AND 99866120;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99866100, 247569, 0, 6060.0, -3305.3, 1.48, 5.52, 30, 0, 0),
(99866101, 247569, 0, 6058.2, -3314.3, 2.08, 0.94, 30, 0, 0),
(99866102, 247569, 0, 6063.6, -3335.7, 2.61, 2.64, 30, 0, 0),
(99866103, 247569, 0, 6076.6, -3314.5, 1.9, 4.34, 30, 0, 0),
(99866104, 247569, 0, 6088.2, -3330.9, 2.06, 6.04, 30, 0, 0),
(99866105, 247569, 0, 6068.7, -3296.0, 2.11, 1.46, 30, 0, 0),
(99866106, 247569, 0, 6310.9, -3354.7, 1.25, 3.16, 30, 0, 0),
(99866107, 247569, 0, 6366.6, -3357.2, 2.54, 4.86, 30, 0, 0),
(99866108, 247569, 0, 6337.7, -3373.9, 3.31, 0.28, 30, 0, 0),
(99866109, 247569, 0, 6373.3, -3331.7, 1.14, 1.98, 30, 0, 0),
(99866110, 247569, 0, 6062.1, -3155.7, 6.91, 3.68, 30, 0, 0),
(99866111, 247569, 0, 6044.4, -3195.8, 3.44, 5.38, 30, 0, 0),
(99866112, 247569, 0, 6073.4, -3158.5, 5.87, 0.8, 30, 0, 0),
(99866113, 247569, 0, 6201.0, -3387.2, 2.16, 2.5, 30, 0, 0),
(99866114, 247569, 0, 6228.7, -3382.8, 1.45, 4.2, 30, 0, 0),
(99866115, 247569, 0, 6204.6, -3407.7, 2.71, 5.9, 30, 0, 0),
(99866116, 247569, 0, 6017.7, -3321.3, 1.83, 1.32, 30, 0, 0),
(99866117, 247569, 0, 5960.3, -3321.7, 1.57, 3.02, 30, 0, 0),
(99866118, 247569, 0, 6013.0, -3313.2, 1.48, 4.72, 30, 0, 0),
(99866119, 247569, 0, 5866.6, -3321.8, 1.79, 0.14, 30, 0, 0),
(99866120, 247569, 0, 5881.7, -3311.9, 1.39, 1.84, 30, 0, 0);

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99866100 AND 99866114;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99866100, 557945, 0, 6078.9, -3293.6, 1.02, 0, 0, 1, 60, 255, 1),
(99866101, 557945, 0, 6074.1, -3324.2, 2.43, 0, 0, 1, 60, 255, 1),
(99866102, 557945, 0, 6067.2, -3315.2, 2.25, 0, 0, 1, 60, 255, 1),
(99866103, 557945, 0, 6050.2, -3309.9, 2.06, 0, 0, 1, 60, 255, 1),
(99866104, 557945, 0, 6357.0, -3367.5, 3.3, 0, 0, 1, 60, 255, 1),
(99866105, 557945, 0, 6340.2, -3359.3, 3.34, 0, 0, 1, 60, 255, 1),
(99866106, 557945, 0, 6332.3, -3345.1, 2.51, 0, 0, 1, 60, 255, 1),
(99866107, 557945, 0, 6087.6, -3175.6, 4.75, 0, 0, 1, 60, 255, 1),
(99866108, 557945, 0, 6052.4, -3164.4, 5.41, 0, 0, 1, 60, 255, 1),
(99866109, 557945, 0, 6089.2, -3203.2, 2.89, 0, 0, 1, 60, 255, 1),
(99866110, 557945, 0, 6211.0, -3367.2, 1.49, 0, 0, 1, 60, 255, 1),
(99866111, 557945, 0, 6225.9, -3392.7, 2.33, 0, 0, 1, 60, 255, 1),
(99866112, 557945, 0, 6015.4, -3349.0, 2.45, 0, 0, 1, 60, 255, 1),
(99866113, 557945, 0, 5987.0, -3344.4, 2.15, 0, 0, 1, 60, 255, 1),
(99866114, 557945, 0, 5881.2, -3302.9, 1.21, 0, 0, 1, 60, 255, 1);

UPDATE `creature_template` SET `AIName`='SmartAI', `npcflag`=16777216 WHERE `entry`=247569;

DELETE FROM `creature_template_addon` WHERE `entry` IN (247569, 247966);
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(247569, '1244365 1244987'),
(247966, '1244355 1244987');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=247569;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(247569, 1244510, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=247569;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(247569, 0, 0, 1, 8, 1, 1244510, 0, 0, 0, 0, 33, 247954, 0, 7, 'Captured Mana Wyrm - On hit by Siphoning - Credit the player, once per spawn'),
(247569, 0, 1, 0, 61, 0, 0, 0, 0, 0, 0, 41, 2000, 30, 1, 'Captured Mana Wyrm - On link - Despawn and respawn');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=247569 AND `SourceEntry`=1244510;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 247569, 1244510, 0, 0, 47, 0, 91494, 8, 0, 0, 'Captured Mana Wyrm - click only while One Elf''s Trash, Another Elf''s Treasure is incomplete');
