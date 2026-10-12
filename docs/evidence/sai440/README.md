# Item 440: smart_scripts + content for maps 1642,1643,1220,1116,2222,870

File: sql/updates/world/master/2026_10_12_04_world_six_maps_smart_scripts.sql (28 INSERT statements; 11366 smart_scripts rows, 12 loot + 35 vendor + 27 queststarter + 1 creature_text rows, 10067 templates flagged SmartAI).
Drop keys: docs/evidence/sai440/drop-keys.txt (15 rows: 9 from drop-keys-from-log, 6 hand-resolved because the log names a creature/guid, not an id).
Tool env: TDB_PORT_LIVE=wow-sai440-db (slice DB, never live); mine = lorewalker-mysql.

Plan (no drop keys): 25093 placed entries, 717 excluded, 24376 kept; loot 12, vendor 35, queststarter 27, text 1 (user decision: ship the 75 content rows); smart_scripts 41882 -> 11381 inserted, 10068 flagged, killcredit_converted=109, killcredit_kept_nag=568.

Baseline (before the file): 362 SmartAIMgr lines (pre-existing: item 369's 290 accepted nags + 72 unrelated).
Round 0 (11381 rows): 944 lines = 362 + 582 new = 568 Kill Credit (accepted) + 14 (b) [5 WaypointPath non-existent, 1 playerOnly param, 2 target.o > 2PI, 1 hostilityMode, 3 DISTANCE_CREATURE guid 10597933, 2 link-not-found].
Round 1 (11366 rows, 15 drop keys): 929 lines = 362 + 567 new, all Kill Credit (accepted); (b) = 0; none of the 362 baseline lines went away.
Content tables: no DBErrors line on the new loot/vendor/queststarter/text rows (their npcflag/incrtime preconditions checked in DB: 0 violations); the 26 content-table DBErrors lines pre-exist (present in the pre-file boot).
Boots: boot A applied the file once (updates row present); boot B (second boot) applied nothing, 929 lines unchanged, no Crash/ASSERT.
Caveat: round 1 ran on a DB reverted by hand (old file's DELETEs + AIName/npcflag/LootID reversal + updates row removed), not a fresh datadir; re-plan reproduced round 0 (11381/10068) before the drop keys.
