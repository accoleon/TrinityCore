-- Pre-Midnight time events for WSE_FUNCTION_TIME_EVENT_PASSED (function 38), rows of world.time_event
-- (created by 2026_11_24_08_world_midnight_normal_dungeon_gates.sql). StartTime is Unix UTC seconds.
-- Ids are named by UISplashScreen.RequiredTimeEventPassed, MythicPlusSeason.StartTimeEvent, LFGDungeons
-- RequiredPlayerConditionId and the WorldStateExpression windows that pair them; dates from the sources named per row.
-- Legacy dungeons are open to enter; the finder rotation and keystones are separate from these gates.
-- Time event 260 has no row: its only gate is PlayerCondition 105396, Mythic Keystone (difficulty 8)
-- of six Dragonflight dungeons outside the Midnight Season 2 rotation, which stay closed on Mythic Keystone. 260 stays in the DELETE.

DELETE FROM `time_event` WHERE `ID` IN (121, 149, 248, 254, 294, 350, 353, 356, 362, 364, 422, 574, 576, 600, 606, 680, 869, 870, 1116, 1216, 1380, 1738);
INSERT INTO `time_event` (`ID`, `StartTime`, `Comment`) VALUES
(121, 1607439600, '2020-12-08 15:00 UTC Shadowlands Season 1 start (MythicPlusSeason 71 StartTimeEvent; TrinityCore CriteriaHandler.cpp HasTimeEventPassed case 121, December 8 2020)'),
(149, 1646146800, '2022-03-01 15:00 UTC Shadowlands Season 3 start (UISplashScreen 44, MythicPlusSeason 80; patch 9.2 Season 3, warcraft.wiki.gg)'),
(248, 1659452400, '2022-08-02 15:00 UTC Shadowlands Season 4 start (UISplashScreen 46, MythicPlusSeason 91; warcraft.wiki.gg Shadowlands Season 4)'),
(254, 1669676400, '2022-11-28 23:00 UTC Dragonflight launch (UISplashScreen 49, MythicPlusSeason 94; 3:00 pm PST)'),
(294, 1683644400, '2023-05-09 15:00 UTC Dragonflight Season 2 start (UISplashScreen 58, MythicPlusSeason 97; warcraft.wiki.gg Dragonflight Season 2)'),
(350, 1699974000, '2023-11-14 15:00 UTC Dragonflight Season 3 start (UISplashScreen 62, MythicPlusSeason 98; warcraft.wiki.gg Dragonflight Season 3)'),
(353, 1713884400, '2024-04-23 15:00 UTC Dragonflight Season 4 start (UISplashScreen 64, MythicPlusSeason 100; warcraft.wiki.gg Dragonflight Season 4)'),
(356, 1724709600, '2024-08-26 22:00 UTC The War Within launch, Heroic dungeons; closes Dragonflight Season 4 (MythicPlusSeason 101; Blizzard post 24117143, 3:00 pm PDT)'),
(362, 1679410800, '2023-03-21 15:00 UTC patch 10.0.7 (UISplashScreen 56)'),
(364, 1683039600, '2023-05-02 15:00 UTC patch 10.1.0 (UISplashScreen 57)'),
(422, 1693926000, '2023-09-05 15:00 UTC patch 10.1.7 (UISplashScreen 60)'),
(574, 1725980400, '2024-09-10 15:00 UTC The War Within Season 1 start: Mythic 0, Heroic seasonal dungeons (UISplashScreen 73, MythicPlusSeason 99; Blizzard post 24117143)'),
(576, 1741100400, '2025-03-04 15:00 UTC The War Within Season 2 start (UISplashScreen 77, MythicPlusSeason 103; Blizzard post 24177506)'),
(600, 1768921200, '2026-01-20 15:00 UTC Midnight pre-patch: The War Within Season 3 ends, first Midnight Mythic+ season (MythicPlusSeason 118; Blizzard post 24244426)'),
(606, 1724364000, '2024-08-22 22:00 UTC The War Within early access: dungeons Normal, Heroic and Mythic 0 gates (UISplashScreen 72; Blizzard post 24117143, 3:00 pm PDT)'),
(680, 1726585200, '2024-09-17 15:00 UTC The War Within Season 1 Mythic+ (Blizzard post 24117143: week of September 17)'),
(869, 1755010800, '2025-08-12 15:00 UTC The War Within Season 3 start, Manaforge Omega (UISplashScreen 86; Blizzard post 24215413)'),
(870, 1755010800, '2025-08-12 15:00 UTC The War Within Season 3 Mythic+ (window [870, 600) beside Midnight [2205, 1552); Blizzard post 24215413: Mythic+ Season 3 week of August 12)'),
(1116, 1754406000, '2025-08-05 15:00 UTC patch 11.2.0 (UISplashScreen 85, MythicPlusSeason 108; Blizzard post 24226730)'),
(1216, 1755615600, '2025-08-19 15:00 UTC Manaforge Omega Raid Finder wing 2 Monsters of the Sands (LFGDungeons 2800), Story Mode (3048) (Blizzard post 24215413)'),
(1380, 1756220400, '2025-08-26 15:00 UTC Manaforge Omega Raid Finder wing 3 Heart of Darkness (LFGDungeons 2801) (Blizzard post 24215413)'),
(1738, 1775574000, '2026-04-07 15:00 UTC March on Quel\'Danas Raid Finder (LFGDungeons 3155) and Story Mode (3137) (Wowhead news 380447; Icy Veins Midnight Season 1 schedule)');
