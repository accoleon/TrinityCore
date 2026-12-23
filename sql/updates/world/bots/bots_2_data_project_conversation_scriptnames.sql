-- Restore conversation_template.ScriptName on the project's own conversations (Telogrus Rift, Alleria's
-- accept) after upstream 2026_10_29_00_world.sql set conversation_quest_who_am_i on every row (UPDATE
-- without WHERE). Upstream 2026_11_07_00_world.sql re-inserts its own rows only; these ids are the
-- project's. Only conversation 25327 uses conversation_quest_who_am_i. Idempotent.

DELETE FROM `conversation_template` WHERE `Id` IN (905291, 905292, 905293, 905294, 905295, 905296, 905297, 905298, 905299, 905300, 905301, 905303, 905304, 905310, 905311);
INSERT INTO `conversation_template` (`Id`, `FirstLineId`, `ScriptName`) VALUES
(905291, 15152, 'conversation_telogrus_plain'),
(905292, 15183, 'conversation_telogrus_meeting'),
(905293, 14247, 'conversation_telogrus_durzaan'),
(905294, 14253, 'conversation_telogrus_plain'),
(905295, 14255, 'conversation_telogrus_plain'),
(905296, 15162, 'conversation_telogrus_plain'),
(905297, 15164, 'conversation_telogrus_plain'),
(905298, 15166, 'conversation_telogrus_plain'),
(905299, 15168, 'conversation_telogrus_plain'),
(905300, 15172, 'conversation_telogrus_plain'),
(905301, 15174, 'conversation_telogrus_plain'),
(905303, 15177, 'conversation_telogrus_plain'),
(905304, 14646, 'conversation_high_elf_ranger_to_ghostlands'),
(905310, 15160, 'conversation_telogrus_plain'),
(905311, 15165, 'conversation_telogrus_plain');
