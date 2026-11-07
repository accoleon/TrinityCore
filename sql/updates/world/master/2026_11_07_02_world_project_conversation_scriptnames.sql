-- Restore conversation_template.ScriptName on the project's own conversations (Telogrus Rift, Alleria's
-- accept) after upstream 2026_10_29_00_world.sql set conversation_quest_who_am_i on every row (UPDATE
-- without WHERE). Upstream 2026_11_07_00_world.sql re-inserts its own rows only; these ids are the
-- project's. Only conversation 25327 uses conversation_quest_who_am_i. Idempotent.
UPDATE `conversation_template` SET `ScriptName` = '' WHERE `ScriptName` = 'conversation_quest_who_am_i' AND `Id` <> 25327;
UPDATE `conversation_template` SET `ScriptName` = 'conversation_high_elf_ranger_to_ghostlands' WHERE `Id` IN (905304);
UPDATE `conversation_template` SET `ScriptName` = 'conversation_telogrus_durzaan' WHERE `Id` IN (905293);
UPDATE `conversation_template` SET `ScriptName` = 'conversation_telogrus_meeting' WHERE `Id` IN (905292);
UPDATE `conversation_template` SET `ScriptName` = 'conversation_telogrus_plain' WHERE `Id` IN (905291,905294,905295,905296,905297,905298,905299,905300,905301,905303,905310,905311);
