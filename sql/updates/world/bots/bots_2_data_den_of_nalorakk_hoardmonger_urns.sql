-- Den of Nalorakk (map 2825) - The Hoardmonger's Food Offering urns (docs/reference/den-of-nalorakk-hoardmonger.md).
-- At Offerings Acquired 6/6 the instance spawns the six urns (manual spawn group 12193); a player's Placing Offering
-- cast (the spellclick) fills one, an Avatar of Starvation walks to it, eats and vanishes with it, and when all six are
-- eaten The Hoardmonger wakes. Positions: the doc's fitted camera positions, z the arena floor beside the Meat Pile.
-- Static spawns in a manual spawn group (not summons): bots' dungeon gate lists the urns as uses by spawn, and a
-- reloaded instance respawns the group through ArmUrns.
-- The urn: a clickable unit (spellclick, like the other offerings) with the waiting look as its template aura.
-- The click casts Placing Offering 1239490 (client data, 2 s) on the urn; its completion fills the urn.
-- The Avatars of Starvation walk to the urns.
-- Server-only map world state: the urns are eaten and The Hoardmonger is attackable. The bots' dungeon gate for
-- The Hoardmonger is done at 1 (characters.bot_dungeon_gate).

DELETE FROM `creature` WHERE `guid` IN (12190010, 12190011, 12190012, 12190013, 12190014, 12190015);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(12190010, 245821, 2825, 16368, 16388, '1,2,8,23,205', 4260.7, -5219.5, 109.3, 4.71, 7200),
(12190011, 245821, 2825, 16368, 16388, '1,2,8,23,205', 4259.5, -5212.9, 109.3, 4.71, 7200),
(12190012, 245821, 2825, 16368, 16388, '1,2,8,23,205', 4253.6, -5217.5, 109.3, 4.71, 7200),
(12190013, 245821, 2825, 16368, 16388, '1,2,8,23,205', 4247.2, -5221.2, 109.3, 4.71, 7200),
(12190014, 245821, 2825, 16368, 16388, '1,2,8,23,205', 4244.5, -5215.7, 109.3, 4.71, 7200),
(12190015, 245821, 2825, 16368, 16388, '1,2,8,23,205', 4239.6, -5218.8, 109.3, 4.71, 7200);

UPDATE `creature_template` SET `ScriptName`='npc_den_of_nalorakk_avatar_of_starvation' WHERE `entry`=241805;
UPDATE `creature_template` SET `faction`=190, `npcflag`=16777216, `unit_flags`=256, `unit_flags2`=67110912, `unit_flags3`=16777216, `ScriptName`='npc_den_of_nalorakk_food_offering' WHERE `entry`=245821;

DELETE FROM `creature_template_addon` WHERE `entry`=245821;
INSERT INTO `creature_template_addon` (`entry`, `auras`) VALUES
(245821, '1239489');

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=245821;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(245821, 1239490, 1);

DELETE FROM `spawn_group` WHERE `groupId`=12193;
INSERT INTO `spawn_group` (`groupId`, `spawnType`, `spawnId`) VALUES
(12193, 0, 12190010),
(12193, 0, 12190011),
(12193, 0, 12190012),
(12193, 0, 12190013),
(12193, 0, 12190014),
(12193, 0, 12190015);

DELETE FROM `spawn_group_template` WHERE `groupId`=12193;
INSERT INTO `spawn_group_template` (`groupId`, `groupName`, `groupFlags`) VALUES
(12193, 'Den of Nalorakk - Food Offering urns (Offerings Acquired 6/6)', 4);

DELETE FROM `spell_script_names` WHERE `spell_id`=1239490;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1239490, 'spell_den_of_nalorakk_placing_offering');

DELETE FROM `world_state` WHERE `ID`=921911;
INSERT INTO `world_state` (`ID`, `DefaultValue`, `MapIDs`, `Comment`) VALUES
(921911, 0, '2825', 'Den of Nalorakk - The Hoardmonger awake (server-only, no client widget; bot gate)');
