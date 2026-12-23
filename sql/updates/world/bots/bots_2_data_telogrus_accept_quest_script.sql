-- the 48962 accept conversation (905304) is created from C++ (quest_telogrus_rift_accept, autoStart=false) instead of SmartAI action 143,
-- so the upstream conversation script starts it once (no 'started multiple times' error). Only id 4 goes; ids 0-3 are upstream.

DELETE FROM `quest_template_addon` WHERE `ID`=48962;
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ScriptName`) VALUES
(48962, 49787, 'quest_telogrus_rift_accept');
