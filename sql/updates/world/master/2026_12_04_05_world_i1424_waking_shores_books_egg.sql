-- Waking Shores, Sendrax chain: Library of Alexstrasza 66000 and A Last Hope 66001.
--
-- Library of Alexstrasza 66000 ("Books saved", kill credit 189921 x4; one hidden optional item objective per book):
-- * The book gameobjects 376941-376946 had no spawn and no loot table. The four books the guide names are spawned
--   at its coordinates (The Waking Shores map 2444; map-to-world fitted on Sendrax 190269 and the egg 190090 spawns):
--   Dracuixote 53.47,22.00, The Scales of Wrath 53.36,22.39, Pride and Protodrakes 54.63,20.36 (ground floor),
--   The Lord of the Wings 54.60,20.62 (top floor); z from the nearest creature spawns of the same floor.
-- * Each book's chest loot id is its own entry, with its quest item (QuestRequired, as gameobject_questitem lists it).
-- * Using a book makes the player cast its "Library of Alexstrasza Quest KC [DNT]" spell (client SpellEffect:
--   kill credit 189921 + create the book item): 373082 -> 192745, 373992 -> 192753, 373993 -> 192754,
--   373994 -> 192755, 373995 -> 192756, 373996 -> 192757.
--
-- A Last Hope 66001 (Meet Sendrax 190269 -> Pick up the egg 191888 -> Carry the egg to safety 190211):
-- * Infused Dragon Egg 190090 (spawn 4222.9,113.4 by the ritual site) is spell-clicked with Carrying Infused Egg
--   374160 (client SpellEffect: kill credit 191888, +80% speed); the click is offered while 66001 is in the log,
--   its carry objective (427562) is still open, the clicker does not carry the egg yet and Sendrax 190269 is near
--   (the second 190090 spawn sits at the safety point and is not clickable).
-- * Egg Returned to Safety Kill Credit [DNT] 190211 (spawn 3735.4,267.4, Zefren's camp) sees a player carrying
--   374160 within 15 yards: the player casts Convo Starter 373622 (client SpellEffect: kill credit 190211) and the
--   egg aura is removed.
-- * 190090 drops its gossip-hello row (no gossip flag; it credited the egg's own entry, no objective of any quest).

-- Books: loot ids and loot rows
UPDATE `gameobject_template` SET `Data1` = `entry`, `AIName` = 'SmartGameObjectAI' WHERE `entry` BETWEEN 376941 AND 376946;

DELETE FROM `gameobject_loot_template` WHERE `Entry` BETWEEN 376941 AND 376946;
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `Chance`, `QuestRequired`, `LootMode`, `GroupId`, `MinCount`, `MaxCount`, `Comment`) VALUES
(376941, 0, 192745, 100, 1, 1, 0, 1, 1, 'The Titanic Comedy'),
(376942, 0, 192753, 100, 1, 1, 0, 1, 1, 'The Scales of Wrath'),
(376943, 0, 192754, 100, 1, 1, 0, 1, 1, 'Dracuixote'),
(376944, 0, 192755, 100, 1, 1, 0, 1, 1, 'The Lord of the Wings'),
(376945, 0, 192756, 100, 1, 1, 0, 1, 1, 'The Red and the Black Flights'),
(376946, 0, 192757, 100, 1, 1, 0, 1, 1, 'Pride and Protodrakes');

-- Books: use -> the player casts the book's kill-credit spell
DELETE FROM `smart_scripts` WHERE `entryorguid` BETWEEN 376941 AND 376946 AND `source_type` = 1;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(376941, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 373082, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'The Titanic Comedy - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376942, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 373992, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'The Scales of Wrath - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376943, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 373993, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Dracuixote - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376944, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 373994, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'The Lord of the Wings - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376945, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 373995, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'The Red and the Black Flights - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376946, 1, 0, 0, 64, 0, 100, 0, 1, 0, 0, 0, 0, 134, 373996, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Pride and Protodrakes - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]');

-- Books: a book is offered only to a player on 66000 who has not saved that book yet
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` BETWEEN 376941 AND 376946 AND `SourceId` = 1;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 376941, 1, 0, 48, 0, 427692, 0, 0, 0, 'The Titanic Comedy - credit only while its book objective is 0'),
(22, 1, 376942, 1, 0, 48, 0, 427709, 0, 0, 0, 'The Scales of Wrath - credit only while its book objective is 0'),
(22, 1, 376943, 1, 0, 48, 0, 427710, 0, 0, 0, 'Dracuixote - credit only while its book objective is 0'),
(22, 1, 376944, 1, 0, 48, 0, 427711, 0, 0, 0, 'The Lord of the Wings - credit only while its book objective is 0'),
(22, 1, 376945, 1, 0, 48, 0, 427712, 0, 0, 0, 'The Red and the Black Flights - credit only while its book objective is 0'),
(22, 1, 376946, 1, 0, 48, 0, 427713, 0, 0, 0, 'Pride and Protodrakes - credit only while its book objective is 0');

-- Books: spawns
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99466430 AND 99466433;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466430, 376943, 2444, 13644, 0, '0', 0, 0, 0, -1, 4202.64, 388.90, 60.0, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Dracuixote
(99466431, 376942, 2444, 13644, 0, '0', 0, 0, 0, -1, 4181.86, 397.70, 60.2, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- The Scales of Wrath
(99466432, 376946, 2444, 13644, 0, '0', 0, 0, 0, -1, 4290.02, 296.17, 55.3, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0), -- Pride and Protodrakes
(99466433, 376944, 2444, 13644, 0, '0', 0, 0, 0, -1, 4276.17, 298.57, 72.0, 0, 0, 0, 0, 1, 30, 255, 1, '', NULL, 0); -- The Lord of the Wings

-- Egg: Infused Dragon Egg 190090 is spell-clicked with Carrying Infused Egg 374160
UPDATE `creature_template` SET `npcflag` = `npcflag` | 0x01000000, `AIName` = '' WHERE `entry` = 190090;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 190090 AND `source_type` = 0;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 190090;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(190090, 374160, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 190090 AND `SourceEntry` = 374160;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(18, 190090, 374160, 0, 0, 9, 0, 66001, 0, 0, 0, 'Infused Dragon Egg - click: A Last Hope 66001 taken'),
(18, 190090, 374160, 0, 0, 48, 0, 427562, 0, 0, 0, 'Infused Dragon Egg - click: carry objective still 0'),
(18, 190090, 374160, 0, 0, 1, 0, 374160, 2, 0, 1, 'Infused Dragon Egg - click: not carrying the egg'),
(18, 190090, 374160, 0, 0, 29, 0, 190269, 80, 0, 0, 'Infused Dragon Egg - click: Sendrax 190269 within 80 yards (the ritual site egg)');

-- Egg: the safety point credits a player carrying the egg
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 190211;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 190211 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190211, 0, 0, 1, 10, 0, 100, 0, 2, 15, 1000, 1000, 0, 134, 373622, 2, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Egg Returned to Safety Kill Credit - OOC LOS (egg carrier) - Invoker cast Convo Starter [DNT]'),
(190211, 0, 1, 0, 61, 0, 100, 0, 0, 0, 0, 0, 0, 28, 374160, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Egg Returned to Safety Kill Credit - Linked - Remove Carrying Infused Egg from the invoker');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceGroup` = 1 AND `SourceEntry` = 190211 AND `SourceId` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(22, 1, 190211, 0, 0, 1, 0, 374160, 2, 0, 0, 'Egg Returned to Safety Kill Credit - the invoker carries the egg 374160');
