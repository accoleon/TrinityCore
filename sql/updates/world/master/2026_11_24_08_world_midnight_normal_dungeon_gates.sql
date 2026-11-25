-- Midnight content gates: WSE_FUNCTION_TIME_EVENT_PASSED (function 38) reads this table (ConditionMgr::LoadConditions).
-- StartTime is Unix UTC seconds; an id with no row has not passed. Realm is in Midnight Season 2.
CREATE TABLE IF NOT EXISTS `time_event` (
  `ID` int unsigned NOT NULL COMMENT 'TimeEvent id (WorldStateExpression function 38 argument)',
  `StartTime` bigint NOT NULL COMMENT 'Unix time, UTC seconds',
  `Comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `time_event` WHERE `ID` IN (2124,1553,1525,2205,2206,1552,1867);
INSERT INTO `time_event` (`ID`,`StartTime`,`Comment`) VALUES
(2124,1772146800,'2026-02-26 23:00 UTC Midnight early access: dungeons Normal, Season 1 Heroic (Wowhead news 380448, 380493)'),
(1553,1772550000,'2026-03-03 15:00 UTC Season 1 Mythic 0 (Wowhead news 380493)'),
(1525,1773759600,'2026-03-17 15:00 UTC Season 1 start: Voidspire and Dreamrift Normal/Heroic (Wowhead Season 1 overview)'),
(2205,1774364400,'2026-03-24 15:00 UTC Voidspire and Dreamrift Mythic, Mythic+ Season 1 (Wowhead Season 1 overview)'),
(2206,1774969200,'2026-03-31 15:00 UTC March on Quel''Danas (Wowhead Season 1 overview)'),
(1552,1786460400,'2026-08-11 15:00 UTC patch 12.1.0, Season 2 rotation Heroic/Mythic 0, Altar of Fangs; closes Season 1 windows (warcraft.wiki.gg Midnight Season 2)'),
(1867,1787065200,'2026-08-18 15:00 UTC Season 2 start: Venomous Abyss, Tidebound Grotto, Mythic+ Season 2 (Blizzard post 24294369)');

-- WSE 50748 (WorldState 21577 == 1 AND WorldState 30438 == 0): realm content switch, Midnight content open
DELETE FROM `world_state` WHERE `ID` IN (21577,27090,29709,27557,28389,28334,29798,29213,28608,30612);
INSERT INTO `world_state` (`ID`,`DefaultValue`,`MapIDs`,`AreaIDs`,`ScriptName`,`Comment`) VALUES
(21577,1,NULL,NULL,'','Midnight content switch (WSE 50748), realm-wide: 1 = open');
