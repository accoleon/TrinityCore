# Item 1220: boss-script cast timelines (Den of Nalorakk)

Staging: `../i1266-run2/` recipe on slice-i1220 (create/level/gear scripts here, `stage.check` current: guide source native, 6 gates),
`Bot.Rotation.Debug = 1`, `Bot.Dungeon.DungeonId = 3051`, `QueueWithoutPlayer = 1`, `PartiesPerDungeon = 9`, 45 level-90 bots.
Single-party smoke skipped (9 parties from the start). Raw windows: RAW-WINDOWS.md. Tally: `timeline-tally.py <sqlite> <Server.log> -v`.

Changes: `ScriptedCastTimeline` (ScriptedCreature.h; dynamic_cast, no CreatureAI virtual); `CollectScriptTimelineCasts` + shared
`AppendBossCast` filter in BotRotationMgrTick.cpp (`source = script_timeline`); Nalorakk / Hoardmonger / Fractured Shivercore implement it;
enemy_timer rows carry `game_ms` (server clock at the emit: predicted start in the script log's clock = game_ms + cast_ms).

## Round 1 (4b1f98ce21, round-tally.txt): Hoardmonger, Sentinel of Winter, Nalorakk
- 1255385 Forceful Roar: 19 casts, 19 predicted >= 2 s ahead, median |err| 13 ms, max 20 ms, 19 within 500 ms.
- 1234233 Spoiled Supplies: 15 casts, 14 predicted, median 24 ms, max 834 ms, 13 within 500 (the 3 early ones: another event's cast held the
  Hoardmonger's EventMap, delaying the energy count).
- 1242860 Echoing Maul: 41 casts, 0 predicted: the dummy reads positive and its damage is credited to 1242887 (fixed in 7d0b77c7b8, unverified).
- 1235829 Winter's Shroud: casts matched 2 ms but each prediction appeared only 0.5-1.9 s ahead (see round 2).
- boss_event rows still present: Hoardmonger 1234021/1234681/1235125/1235129 (84), Sentinel of Winter 1235656 (7).
## Round 2 (7d0b77c7b8, round2-tally.txt): Hoardmonger, Sentinel of Winter (Nalorakk not reached within budget)
- 1234233: 15 casts, 15 predicted, median 20 ms, max 794 ms, 14 within 500.
- 1235829: 100 casts, 248 rows (round 1: 8), still only 0.5-1.9 s ahead; 18 matched (the tally's 2 s lead rule: they read -2 s).
  Open: the rows come from the legacy look-ahead (2 s) path; the timeline path (6 s) lists Shivercore no earlier.

## Round 3 (5d821b529d, round3-tally.txt, timeline-tally2.py): 9 instances through Hoardmonger, Sentinel of Winter, Nalorakk
Predicted = a row with land_ms >= 2000 precedes the cast and predicts its start within 3 s; error = latest step row's game_ms + cast_ms - logged start.
- 1242887 Echoing Maul: 45 casts, 44 predicted, median |err| 3 ms, max 246 ms, 44 within 500; start lead median 1.8 s, min 0.4 s (HorizonMs caps it);
  the row listed during the cast predicts its end: 44 of 45 casts, median 10 ms. The one miss: i2 at log 2400288 (energy 83, 4 players alive): the
  two rows seen predicted the cast 2.4 s early and 1.6 s late; cause not found (only Echo Spectral Slashes in the window).
- 1255385 Forceful Roar: 20 casts, 20 predicted, median 10 ms, max 56 ms.
- 1234233 Spoiled Supplies: 17 casts, 17 predicted, median 29 ms, max 282 ms (round 1: 834 ms).
- 1235829 Winter's Shroud: 91 casts, 87 predicted (hit lead land_ms 4-6 s), median 3 ms, max 9 ms; start lead median 1.7 s (rows 0.6-1.9 s before the start, 4 s cast). 4 casts (i3 x2, i7 x2) have no row in the window.
- boss_event rows present: Hoardmonger 1234021/1234681/1235125/1235129 (79), Sentinel of Winter 1235656 (11).
- The first Maul of each of the 9 instances is predicted; the learned 1242887 store was already filled (120-158 hits, persisted), so a first Maul with no learned damage was not observed; the rows carry the SpellInfo estimate (10-14k) beside the learned damage.
