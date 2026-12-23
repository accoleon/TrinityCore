-- Scout Tomul (185882) at the Ohn'ahran Plains entry, Sansok Khan (181217) at the caravan camp and
-- the Shikaar Scout (192387) who starts Welcome at Our Fire (65783).
-- The sniffed spawns sit in per-area phases (phase_area is not wired here), so they spawn in phase 0.

DELETE FROM `creature` WHERE `guid` IN (99467463, 99467464, 99467465);
INSERT INTO `creature` (`guid`, `id`, `map`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99467463, 185882, 2444, 1, 214.257, 934.914, 352.333, 6.26711, 300),
(99467464, 181217, 2444, 0, 143.292, 325.858, 349.969, 1.26212, 120),
(99467465, 192387, 2444, 1, 159.604, 865.993, 368.276, 0.201398, 120);
