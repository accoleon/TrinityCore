-- Item 552: the 48962 accept conversation (905304) is created from C++ (quest_telogrus_rift_accept, autoStart=false) instead of SmartAI action 143,
-- so the upstream conversation script starts it once (no 'started multiple times' error). Only id 4 goes; ids 0-3 are upstream.
DELETE FROM `smart_scripts` WHERE `entryorguid` = 130919 AND `source_type` = 0 AND `id` = 4;
UPDATE `quest_template_addon` SET `ScriptName` = 'quest_telogrus_rift_accept' WHERE `ID` = 48962;
