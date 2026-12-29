-- Prey hunts: the Hunt Table in Astalor's Sanctum and the creatures and objects of a hunt (zone_quel_thalas_prey_hunt.cpp).
-- Hunt Table 245824: Silvermoon City 56.77, 65.35 on UiMap 2393, on the lower floor (area 16634).
-- Its script opens the adventure map itself (GossipNPCOption 59105, UiMap 2561). The client is told of the gossip flag
-- only for a creature with a gossip menu, so it takes the Quel'Thalas adventure map menu 38539.
-- Charged Anguish Crystal, Minor Coalescing Anguish and the fifteen traps are used by a spellclick cast of the hunter.
-- The ambushers 247334-247363 take Riposte 1260432 from a spellclick; PreyHuntMgr gives them the npcflag only then.
-- Levels: the content tuning of the hunt quests (80-90).
-- Personal Phase - Aura 1248794 puts the hunter into phase 27237 for the crystal; phase 169 keeps the unphased world in
-- sight during the final part of the hunt (Final Strike 1259096).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=169 AND `SourceEntry` IN (15355, 15458, 15947, 15968);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(26, 169, 15355, 0, 0, 1, 0, 1259096, 0, 0, '', 'Apply phase 169 if has aura 1259096 (Final Strike)'),
(26, 169, 15458, 0, 0, 1, 0, 1259096, 0, 0, '', 'Apply phase 169 if has aura 1259096 (Final Strike)'),
(26, 169, 15947, 0, 0, 1, 0, 1259096, 0, 0, '', 'Apply phase 169 if has aura 1259096 (Final Strike)'),
(26, 169, 15968, 0, 0, 1, 0, 1259096, 0, 0, '', 'Apply phase 169 if has aura 1259096 (Final Strike)');

DELETE FROM `creature` WHERE `guid`=12198000;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(12198000, 245824, 8549, -4928.5, 25.31, 2.16);

UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `ScriptName`='npc_prey_hunt_table' WHERE `entry`=245824;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry` IN (247042, 247053, 247070, 247071, 247072, 247073, 247074, 247075, 247076, 247077, 247078, 247079, 247080, 247081, 247082, 249029, 257203);

DELETE FROM `creature_template_difficulty` WHERE `Entry`=257205;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(257205, 0, 5224, 11, 2, 340272, 72);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=245824;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(245824, 38539);

UPDATE `gameobject_template` SET `ScriptName`='go_prey_remnant_of_anguish' WHERE `entry`=555631;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` IN (247042, 247053, 247070, 247071, 247072, 247073, 247074, 247075, 247076, 247077, 247078, 247079, 247080, 247081, 247082, 247334, 247335, 247336, 247337, 247338, 247339, 247340, 247341, 247342, 247343, 247344, 247345, 247346, 247347, 247348, 247349, 247350, 247351, 247352, 247353, 247354, 247355, 247356, 247357, 247358, 247359, 247360, 247361, 247362, 247363, 249029, 257203);
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(247042, 1242005, 1),
(247053, 1242005, 1),
(247070, 1242005, 1),
(247071, 1242005, 1),
(247072, 1242005, 1),
(247073, 1242005, 1),
(247074, 1242005, 1),
(247075, 1242005, 1),
(247076, 1242005, 1),
(247077, 1242005, 1),
(247078, 1242005, 1),
(247079, 1242005, 1),
(247080, 1242005, 1),
(247081, 1242005, 1),
(247082, 1242005, 1),
(247334, 1260432, 1),
(247335, 1260432, 1),
(247336, 1260432, 1),
(247337, 1260432, 1),
(247338, 1260432, 1),
(247339, 1260432, 1),
(247340, 1260432, 1),
(247341, 1260432, 1),
(247342, 1260432, 1),
(247343, 1260432, 1),
(247344, 1260432, 1),
(247345, 1260432, 1),
(247346, 1260432, 1),
(247347, 1260432, 1),
(247348, 1260432, 1),
(247349, 1260432, 1),
(247350, 1260432, 1),
(247351, 1260432, 1),
(247352, 1260432, 1),
(247353, 1260432, 1),
(247354, 1260432, 1),
(247355, 1260432, 1),
(247356, 1260432, 1),
(247357, 1260432, 1),
(247358, 1260432, 1),
(247359, 1260432, 1),
(247360, 1260432, 1),
(247361, 1260432, 1),
(247362, 1260432, 1),
(247363, 1260432, 1),
(249029, 1248063, 1),
(257203, 1270993, 1);

DELETE FROM `phase_area` WHERE `AreaId` IN (15458, 15947, 15968) AND `PhaseId` IN (169, 23677);
DELETE FROM `phase_area` WHERE `AreaId`=15355 AND `PhaseId`=169;
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`) VALUES
(15355, 169, 'Harandar - Prey hunt, final part'),
(15458, 169, 'Voidstorm - Prey hunt, final part'),
(15458, 23677, 'Voidstorm - Flicker in the Dark, fight against T\'era'),
(15947, 169, 'Zul\'Aman - Prey hunt, final part'),
(15968, 169, 'Eversong Woods - Prey hunt, final part');

DELETE FROM `spell_script_names` WHERE `spell_id` IN (1242005, 1248063, 1260432, 1270993);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1242005, 'spell_prey_use_hunt_object'),
(1248063, 'spell_prey_use_hunt_object'),
(1260432, 'spell_prey_use_hunt_object'),
(1270993, 'spell_prey_use_hunt_object');
