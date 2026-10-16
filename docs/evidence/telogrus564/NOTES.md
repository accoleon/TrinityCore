# Item 564 - Telogrus Rift polish from retail video 2 (slice telogrus564)

Tests (client-driven, native paladin Andra guid 4, `.gm off`; `telogrus use/kill/tp` console hooks skip the clicks except portal 1): `a_entry_portal1.test` (entry, meeting, stage 3, portal 1 refused then used, portals 2 and 3), `d_portal3_exit.test`, `e_exit.test` (boss, exit rift, Stormwind), `f_death.test` (die at 1330,2860 + release), `g_entry_timing.test` (143640 timing). Raw PNGs: stacks/evidence-archive-20261015/docs/evidence/telogrus564/ (RAW-WINDOWS.md).

## Changes (src/server/scripts/Custom/Scenarios/TelogrusRift.cpp + 2 migrations)
1. Portal2Dest 1824.4,3291.3 (ground z 90.8), Portal3Dest 2044.5,3337.6 (z 58.3). Nhr'ghesh (Portal2Dest+14 -> 1838.4,3291.3 z 93.3) and Dark Manifestations (10 yd ring, z 88-93) still land on ground.
2. Entry 1385.3,2859.2 (z 58.2 = ground): `lfg_dungeon_template` 1616 (this is where the scenario entry point is defined; spellclick 250798 goes through the LFG dungeon position) + `world_safe_locs` 90555 in `sql/updates/world/master/2026_10_15_08_world_telogrus_564_polish.sql`; the re-entry resume path uses `EntryPos`.
3. Stormwind exit -8178.5,791.3, z 73.97 (what the server grounded 75.8 to; DB read-back after the exit: map 0 -8178.5 791.3 73.9705 o 0.7826 = facing Aysa 126332). Minimap showed 53.6,15.8 (video 53.62,15.77).
4. Landing lines (`LandingLine()` schedules EVENT_LANDING_LINE after the teleport): portal 1 landing -> new conversation 905310 (ConversationLine 15160 = 142674 'Even shattered as it is...', Durzaan, then 15161 = 142686 Alleria, which is part of the same retail chain); portal 2 landing (+1 s) -> CONVO_STAGE6 905295 (141061 'This void storm...' + 141062 Durzaan); portal 3 landing (+9 s as in video 2) -> new 905311 (15165 = 142689 'There! Durzaan is using...'). Before: 142674 was in no conversation (never played); 'This void storm' was fired at portal use; 142689 was the 2nd line of CONVO_STAGE8 (905297, fires at Nhr'ghesh's death). To split STAGE8, hotfixes `conversation_line` 15164 is overridden with NextConversationLineID 0 (`sql/updates/hotfixes/master/2026_10_15_02_hotfixes_telogrus_564_convo_line.sql`, hotfix_data Id 1325709, TableHash 0x36A094C7 read from ConversationLine.db2 header). 905297 now plays only 142660 at death. CONVO_STAGE9 (142666 'The void will transform you') moved from portal 3 use to the first forge use (video 2: plays at 1/3 forges); forges themselves are item 565.
5. 143640 CONVO_APPROACH: EVENT_APPROACH_TALK 4 s -> 8 s (still skipped if the gossip was taken). Log: `player Andra entered ... (t=61262 ms)` -> `conversation 905291 started ... (t=69256 ms)` = 7.99 s.
6. Portal 1 gate: `conversation_telogrus` is now `template<uint32 EndData>` (0 = no hook); `conversation_telogrus_durzaan` (conversation_template 905293 ScriptName) sends DATA_DURZAAN_DONE at the last line's end; UseObject refuses portal 1 (before any Feed) until `_durzaanTalkDone`. Resume/re-entry sets it true. Log: `portal 1 use REFUSED for Andra (stage 3 conversation still running)` ... `stage 3 conversation ended, portal 1 usable` (57 s later) then the click works: `conversation 905310 started ... at 1530.5,2981.6,16.5`.
- Added a `conversation N started for X at x,y,z (t=ms)` INFO line in Convo() (evidence aid) and `(t=ms)` on the entered line.

## Id collision caught
First attempt used 905304/905305 for the new conversations; 905304 is the item 552 quest-accept conversation. Ids are 905310/905311 now; the slice DB rows damaged in between were repaired by hand in the slice DB only (never applied to live).

## Acceptance (slice log lines; positions are the player's position when the conversation started, <=3 s after landing)
- entry: `conversation 905291 started for Andra at 1385.3,2859.2,58.2`
- portal 1 landing: `conversation 905310 started for Andra at 1530.5,2981.6,16.5`
- portal 2 landing: `conversation 905295 started for Andra at 1824.4,3291.3,90.8`
- Nhr'ghesh death: `conversation 905297 started ... 1824.4,3291.3,90.8` (142660 only)
- portal 3 landing: `conversation 905311 started for Andra at 2044.5,3337.6,58.3`
- Stormwind: DB map 0 -8178.5 791.3 73.97 o 0.7826
- death at 1330,2860 + `RepopMe()`: characters row -> map 1622, 1385.3 2859.2 58.17 (new graveyard 90555).

## Not verified
- `.gps` chat text was covered by the harness overlay (launched with harness): positions come from the log/DB, plus PNGs of the overlay-covered screen. Video 2's 9 s offset on 'There! Durzaan' is by code (9 s event), no t= line for the portal 3 `use` itself.
- Whether the client actually renders the split 15164 hotfix (server side loads it: 905297 plays 142660 only); no screenshot of the chat line.
- Portal 1 was clicked in the client; portals 2/3 and forges were driven with `telogrus use`.
