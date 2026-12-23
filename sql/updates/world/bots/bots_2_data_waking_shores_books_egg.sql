-- Waking Shores, Sendrax chain: Library of Alexstrasza 66000 and A Last Hope 66001.
-- Library of Alexstrasza 66000 ("Books saved", kill credit 189921 x4; one hidden optional item objective per book):
-- * The book gameobjects 376941-376946 had no spawn and no loot table. The four books the guide names are spawned
-- at its coordinates (The Waking Shores map 2444; map-to-world fitted on Sendrax 190269 and the egg 190090 spawns):
-- Dracuixote 53.47,22.00, The Scales of Wrath 53.36,22.39, Pride and Protodrakes 54.63,20.36 (ground floor),
-- The Lord of the Wings 54.60,20.62 (top floor); z from the nearest creature spawns of the same floor.
-- * Each book's chest loot id is its own entry, with its quest item (QuestRequired, as gameobject_questitem lists it).
-- * Using a book makes the player cast its "Library of Alexstrasza Quest KC [DNT]" spell (client SpellEffect:
-- kill credit 189921 + create the book item): 373082 -> 192745, 373992 -> 192753, 373993 -> 192754,
-- 373994 -> 192755, 373995 -> 192756, 373996 -> 192757.
-- A Last Hope 66001 (Meet Sendrax 190269 -> Pick up the egg 191888 -> Carry the egg to safety 190211):
-- * Infused Dragon Egg 190090 (spawn 4222.9,113.4 by the ritual site) is spell-clicked with Carrying Infused Egg
-- 374160 (client SpellEffect: kill credit 191888, +80% speed); the click is offered while 66001 is in the log,
-- its carry objective (427562) is still open, the clicker does not carry the egg yet and Sendrax 190269 is near
-- (the second 190090 spawn sits at the safety point and is not clickable).
-- * Egg Returned to Safety Kill Credit [DNT] 190211 (spawn 3735.4,267.4, Zefren's camp) sees a player carrying
-- 374160 within 15 yards: the player casts Convo Starter 373622 (client SpellEffect: kill credit 190211) and the
-- egg aura is removed.
-- * 190090 drops its gossip-hello row (no gossip flag; it credited the egg's own entry, no objective of any quest).
-- Books: loot ids and loot rows
-- Books: use -> the player casts the book's kill-credit spell
-- Books: a book is offered only to a player on 66000 who has not saved that book yet
-- Books: spawns
-- Dracuixote
-- The Scales of Wrath
-- Pride and Protodrakes
-- The Lord of the Wings
-- Egg: Infused Dragon Egg 190090 is spell-clicked with Carrying Infused Egg 374160
-- Egg: the safety point credits a player carrying the egg

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((18, 190090, 374160), (22, 1, 190211), (22, 1, 376941), (22, 1, 376942), (22, 1, 376943), (22, 1, 376944), (22, 1, 376945), (22, 1, 376946));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(18, 190090, 374160, 0, 0, 1, 0, 374160, 2, 0, '', 1, 'Infused Dragon Egg - click: not carrying the egg'),
(18, 190090, 374160, 0, 0, 9, 0, 66001, 0, 0, '', 0, 'Infused Dragon Egg - click: A Last Hope 66001 taken'),
(18, 190090, 374160, 0, 0, 29, 0, 190269, 80, 0, '', 0, 'Infused Dragon Egg - click: Sendrax 190269 within 80 yards (the ritual site egg)'),
(18, 190090, 374160, 0, 0, 48, 0, 427562, 0, 0, '', 0, 'Infused Dragon Egg - click: carry objective still 0'),
(22, 1, 190211, 0, 0, 1, 0, 374160, 2, 0, '', 0, 'Egg Returned to Safety Kill Credit - the invoker carries the egg 374160'),
(22, 1, 376941, 1, 0, 48, 0, 427692, 0, 0, '', 0, 'The Titanic Comedy - credit only while its book objective is 0'),
(22, 1, 376942, 1, 0, 48, 0, 427709, 0, 0, '', 0, 'The Scales of Wrath - credit only while its book objective is 0'),
(22, 1, 376943, 1, 0, 48, 0, 427710, 0, 0, '', 0, 'Dracuixote - credit only while its book objective is 0'),
(22, 1, 376944, 1, 0, 48, 0, 427711, 0, 0, '', 0, 'The Lord of the Wings - credit only while its book objective is 0'),
(22, 1, 376945, 1, 0, 48, 0, 427712, 0, 0, '', 0, 'The Red and the Black Flights - credit only while its book objective is 0'),
(22, 1, 376946, 1, 0, 48, 0, 427713, 0, 0, '', 0, 'Pride and Protodrakes - credit only while its book objective is 0');

UPDATE `creature_template` SET `faction`=3276, `npcflag`=16777216 WHERE `entry`=190090;
UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=190211;

DELETE FROM `gameobject` WHERE `guid` IN (99466430, 99466431, 99466432, 99466433);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99466430, 376943, 2444, 13644, 4202.64, 388.9, 60, 1, 30, 255, 1),
(99466431, 376942, 2444, 13644, 4181.86, 397.7, 60.2, 1, 30, 255, 1),
(99466432, 376946, 2444, 13644, 4290.02, 296.17, 55.3, 1, 30, 255, 1),
(99466433, 376944, 2444, 13644, 4276.17, 298.57, 72, 1, 30, 255, 1);

DELETE FROM `gameobject_loot_template` WHERE `Entry` IN (376941, 376942, 376943, 376944, 376945, 376946);
INSERT INTO `gameobject_loot_template` (`Entry`, `ItemType`, `Item`, `QuestRequired`, `Comment`) VALUES
(376941, 0, 192745, 1, 'The Titanic Comedy'),
(376942, 0, 192753, 1, 'The Scales of Wrath'),
(376943, 0, 192754, 1, 'Dracuixote'),
(376944, 0, 192755, 1, 'The Lord of the Wings'),
(376945, 0, 192756, 1, 'The Red and the Black Flights'),
(376946, 0, 192757, 1, 'Pride and Protodrakes');

UPDATE `gameobject_template` SET `Data1`=376941, `AIName`='SmartGameObjectAI' WHERE `entry`=376941;
UPDATE `gameobject_template` SET `Data1`=376942, `AIName`='SmartGameObjectAI' WHERE `entry`=376942;
UPDATE `gameobject_template` SET `Data1`=376943, `AIName`='SmartGameObjectAI' WHERE `entry`=376943;
UPDATE `gameobject_template` SET `Data1`=376944, `AIName`='SmartGameObjectAI' WHERE `entry`=376944;
UPDATE `gameobject_template` SET `Data1`=376945, `AIName`='SmartGameObjectAI' WHERE `entry`=376945;
UPDATE `gameobject_template` SET `Data1`=376946, `AIName`='SmartGameObjectAI' WHERE `entry`=376946;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=190090;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(190090, 374160, 3);

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (376941, 376942, 376943, 376944, 376945, 376946);
DELETE FROM `smart_scripts` WHERE `entryorguid`=190211 AND `source_type`=0 AND `id`=1 AND `link`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(190211, 0, 1, 0, 61, 0, 28, 374160, 0, 7, 'Egg Returned to Safety Kill Credit - Linked - Remove Carrying Infused Egg from the invoker'),
(376941, 1, 0, 0, 64, 1, 134, 373082, 2, 7, 'The Titanic Comedy - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376942, 1, 0, 0, 64, 1, 134, 373992, 2, 7, 'The Scales of Wrath - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376943, 1, 0, 0, 64, 1, 134, 373993, 2, 7, 'Dracuixote - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376944, 1, 0, 0, 64, 1, 134, 373994, 2, 7, 'The Lord of the Wings - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376945, 1, 0, 0, 64, 1, 134, 373995, 2, 7, 'The Red and the Black Flights - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]'),
(376946, 1, 0, 0, 64, 1, 134, 373996, 2, 7, 'Pride and Protodrakes - On use - Invoker cast Library of Alexstrasza Quest KC [DNT]');
