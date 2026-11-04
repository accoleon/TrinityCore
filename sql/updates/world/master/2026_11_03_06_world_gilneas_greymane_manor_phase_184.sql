-- Greymane Manor: phase 184 (Phase - Quest Zone-Specific 09, spell 69077) holds Queen Mia Greymane
-- 36606 (14465 "To Greymane Manor" ender, 14466 giver), Princess Tess 36742 and the manor's villagers,
-- but no spell_area row gave it, so a player never saw the ender.
-- RoleplayCore's Mountain Horse 36540 (zone_duskhaven.cpp, commented out) adds 69077 when the 14465
-- ride ends; with the ride unported the phase starts with 14465 taken (derived) and ends when 14466 is
-- rewarded, where phase 186 (69484) starts.
DELETE FROM `spell_area` WHERE `spell`=69077 AND `area` IN (4714,4755);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(69077,4714,14465,14466,0,0,2,3,74,11),
(69077,4755,14465,14466,0,0,2,3,74,11);
