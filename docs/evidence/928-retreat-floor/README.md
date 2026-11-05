# Item 928: retreat line walked on the bot's floor

Slice `slice-i928`, bot Sarsam (druid, Night Elf Starter step 39) teleported into Shadowthread Cave
(map 1, ~10950 935 1341), `Bot.Retreat.FloorPct = 95` in the slice conf so a normal fight retreats.

Before/after shape (Bots.log `retreat line` diag, same position and direction, old UpdateAllowedPositionZ z vs traced z):
- from (10999.1, 948.0, 1335.8) dir (1.00, -0.02)... old z 1108.3, traced z 1337.4 at (11001.6, 948.0), reach 2.5 yd
- from (10999.1, 948.0, 1335.8) dir (0.72, 0.69): old z 1161.6, traced z 1336.7, reach 2.5 yd
- from (10971.6, 979.3, 1334.1) dir (1.00, -0.02): old z 1310.9, traced z 1335.6, reach 16.5 yd

Queries: `sqlite3 -readonly logs/worldserver/bots-events.sqlite` on run 3, guid 19, feature steer, caller quest
(`json_extract(payload,'$.caller')='quest'`): dst_z of 74 legs 1321..1342, 0 blocked, 2 walk_reject below_ground
(2.6 yd navmesh/floor gaps on hunt legs, no retreat destination involved).
