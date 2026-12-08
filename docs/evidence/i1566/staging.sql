-- Item 1566 copy of the item 1385 staging, names substituted with this slice pool's own bots (Aimery->Keelor, Chom->Alonsus,
-- Clinton->Vpdkrune, Franklin->Elgar, Keltis->Vpdkrunf, Enseth->Jaaron; Gage, Graham and Ecthis share a game account
-- with Anders or Joel, so they can never be online beside them); Phillip is the level-89 control.
-- Slice DB staging (never live): every guide the 25 level-90 bots and the level-89 control could be selected
-- onto is finished. The set is a superset of BotGuideMgr::SelectRouteInternal's filter: every enabled
-- bot_guide_map guide (any kind, both sources) whose race column admits the bot's race, plus the Chromie Time
-- guide; class, faction and band are left to the selection itself (a finished row for a guide the bot could
-- never select changes nothing). The bots' persisted route cursors are dropped, so EnsureStarted selects
-- instead of resuming. Applied with the worldserver stopped (the cursor and the history are read at login).
SET @set := 'Phillip,Agdem,Yves,Sarsam,Halsey,Fanley,Kevyn,Jayson,Hrwarr,Hrdruid,Zenet,Kozal,Wgwarr,Wghunt,Wgdruid,Wgmage,Anders,Argyll,Joel,Gunnar,Keelor,Alonsus,Vpdkrune,Elgar,Vpdkrunf,Jaaron';
USE characters;
INSERT INTO bot_route_history (guid, name, race, class, route_key, source, map_id, entered_at, exited_at, level_entry, level_exit, exit_reason)
SELECT c.guid, c.name, c.race, c.class, g.guide, g.source, 0, NOW(), NOW(), c.level, c.level, 'reselect'
  FROM characters c
  JOIN (SELECT DISTINCT guide, source, race FROM bot_guide_map WHERE enabled = 1
        UNION SELECT 'Leveling Guides\\Starter Guides\\Chromie Time', 'zygor', 0) g ON g.race IN (0, c.race)
 WHERE FIND_IN_SET(c.name, @set);
DELETE r FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
SELECT c.name, c.level, COUNT(DISTINCT h.route_key) AS finished
  FROM characters c LEFT JOIN bot_route_history h ON h.guid = c.guid AND h.exit_reason IN ('reselect','park','next_chain')
 WHERE FIND_IN_SET(c.name, @set) GROUP BY c.guid ORDER BY c.guid;
SELECT COUNT(*) AS cursors_left FROM character_bot_route r JOIN characters c ON c.guid = r.guid WHERE FIND_IN_SET(c.name, @set);
