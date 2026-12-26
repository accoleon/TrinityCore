-- The floor a boss encounter is fought on, by boss entry: every spot a party bot picks stays within `radius` of the centre
-- (BotHazard LoadCreatureRows). A centre of NULL is the boss's home position. bot_encounter_arena_harm: the spell that
-- harms a player outside it.

DELETE FROM `bot_boss_arena` WHERE `entry` IN (244100, 246404);
INSERT INTO `bot_boss_arena` (`entry`, `radius`, `centre_x`, `centre_y`, `centre_z`, `comment`) VALUES
(244100, 29.5, 4587.5, -5209.5, 52.18, 'Sentinel of Winter arena: the disc inside the blizzard edge (Blizzard\'s Wrath 1236289 past it)'),
(246404, 28, 4996, -4849, -23.41, 'Nalorakk arena: largest navmesh floor disc (30 yd at 4996,-4849, data/mmaps 2825) less 2 yd');

DELETE FROM `bot_encounter_arena_harm` WHERE `dungeon_encounter_id`=3208;
INSERT INTO `bot_encounter_arena_harm` (`dungeon_encounter_id`, `spell_id`, `comment`) VALUES
(3208, 1236289, 'Sentinel of Winter: Blizzard\'s Wrath on every player in its fight past the blizzard\'s edge');
