-- The Light's Brand (86545): a player who walks into a Burning Light (239571), or clicks it, delivers it to Arator at once: its aura
-- 1225525 credits the hidden pick-up (239571), 1225566 the delivery (240626). The Decimus (240690) of the end of the fight is revealed by a
-- click, Unleashing (1225692), which credits 240688.
-- Points: the lights inside the quest_poi area, Decimus at his map point. Ground z: the navmesh floor.
-- Estimates: the number and places of the lights, their reach and respawn, that a light counts where it is
-- picked up and takes a click.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=1 AND `SourceEntry`=239571 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=240690 AND `SourceEntry` IN (1225692, 1232135) AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=239571 AND `SourceEntry`=1225566 AND `SourceId`=0;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=5 AND `SourceEntry`=240690 AND `SourceId`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 239571, 0, 0, 47, 0, 86545, 8, 0, 0, '', 'Burning Light - while The Light''s Brand is in progress'),
(22, 1, 239571, 0, 0, 48, 0, 459541, 0, 15, 1, '', 'Burning Light - while its objective is open'),
(18, 239571, 1225566, 0, 0, 47, 0, 86545, 8, 0, 0, '', 'Burning Light - click while The Light''s Brand is in progress'),
(18, 239571, 1225566, 0, 0, 48, 0, 459541, 0, 15, 1, '', 'Burning Light - click while its objective is open'),
(18, 240690, 1225692, 0, 0, 47, 0, 86545, 8, 0, 0, '', 'Decimus - click while The Light''s Brand is in progress'),
(18, 240690, 1225692, 0, 0, 48, 0, 459541, 0, 15, 0, '', 'Decimus - click once the lights are delivered'),
(18, 240690, 1225692, 0, 0, 48, 0, 459580, 0, 0, 0, '', 'Decimus - click until he is revealed'),
(32, 5, 240690, 0, 0, 47, 0, 86545, 8, 0, 0, '', 'Decimus - visible while The Light''s Brand is in progress'),
(32, 5, 240690, 0, 0, 48, 0, 459541, 0, 15, 0, '', 'Decimus - visible once the lights are delivered'),
(32, 5, 240690, 0, 0, 48, 0, 459580, 0, 0, 0, '', 'Decimus - visible until he is revealed');

DELETE FROM `creature` WHERE `guid` BETWEEN 99988381 AND 99988395;
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99988381, 239571, 2771, 750, 617, -303.86, 0.4, 20, 0, 0),
(99988382, 239571, 2771, 759, 605, -303.99, 2.1, 20, 0, 0),
(99988383, 239571, 2771, 741, 605, -303.77, 3.8, 20, 0, 0),
(99988384, 239571, 2771, 768, 614, -303.9, 5.5, 20, 0, 0),
(99988385, 239571, 2771, 756, 632, -303.81, 0.92, 20, 0, 0),
(99988386, 239571, 2771, 741, 626, -303.84, 2.62, 20, 0, 0),
(99988387, 239571, 2771, 753, 593, -304.41, 4.32, 20, 0, 0),
(99988388, 239571, 2771, 741, 593, -302.49, 6.02, 20, 0, 0),
(99988389, 239571, 2771, 744, 641, -303.85, 1.44, 20, 0, 0),
(99988390, 239571, 2771, 768, 626, -303.66, 3.14, 20, 0, 0),
(99988391, 239571, 2771, 729, 605, -302.49, 4.84, 20, 0, 0),
(99988392, 239571, 2771, 729, 632, -303.79, 0.26, 20, 0, 0),
(99988393, 239571, 2771, 771, 602, -303.86, 1.96, 20, 0, 0),
(99988394, 239571, 2771, 765, 587, -305.23, 3.66, 20, 0, 0),
(99988395, 240690, 2771, 729, 616, -303.62, 1.6, 20, 0, 0);

UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=239571;
UPDATE `creature_template` SET `npcflag`=16777216 WHERE `entry`=240690;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (239571);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (239571);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(239571, 0, 0, 1, 10, 0, 2, 5, 0, 0, 1, 134, 1225525, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Burning Light - Player within 5 yd - Burning Light, credit 239571'),
(239571, 0, 1, 2, 61, 0, 0, 0, 0, 0, 0, 134, 1225566, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Burning Light - Linked - Credit 240626 of the delivery'),
(239571, 0, 2, 0, 61, 0, 0, 0, 0, 0, 0, 41, 100, 20, 0, 0, 0, 1, 0, 0, 0, 0, 'Burning Light - Linked - Despawn and respawn'),
(239571, 0, 3, 4, 73, 0, 0, 0, 0, 0, 0, 134, 1225525, 2, 0, 0, 0, 7, 0, 0, 0, 0, 'Burning Light - On spell click - Burning Light, credit 239571'),
(239571, 0, 4, 0, 61, 0, 0, 0, 0, 0, 0, 41, 100, 20, 0, 0, 0, 1, 0, 0, 0, 0, 'Burning Light - Linked - Despawn and respawn');

UPDATE `creature_template` SET `AIName`='' WHERE `entry`=240690;
DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid`=240690;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (239571, 240690);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(239571, 1225566, 1),
(240690, 1225692, 1);
