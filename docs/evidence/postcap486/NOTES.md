# Item 486 - post-cap goal ladder (run 1)

## What changed
- `BotGuideKind` enum (BotGuideMgr.h) mirrors the SQL ENUM; **values are 1-based** (`CAST(kind AS UNSIGNED)` of an ENUM is its 1-based index - the first build used 0-based and mis-read every row).
- `CHAR_SEL_BOT_GUIDE_MAP` selects `CAST(kind AS UNSIGNED)`; `BotGuideCandidate::Side` -> `Kind`.
- `SelectRoute` = zone first (`SelectRouteOfKind(Zone)`, quiet at cap), then at cap the ladder daily, reputation, side, profession, petsmount, achievement, title, raiding (logs `not implemented (#603)`, returns nullptr -> caller's "better a repeat" fallback). `SelectRouteInternal(bot, kind, ...)` filters one kind; below cap every non-zone kind is refused into SideCount (item-479 counters). `IsSideGuide` = kind != Zone (ResumeRouteCursor unchanged otherwise).
- Migration `2026_10_17_03_characters_bot_guide_map_postcap.sql`: MODIFY ENUM (guarded), delete + re-insert `daily` rows (216) from `bot_guide_step`. Re-runnable after import-routes (must run AFTER the 2026_10_13_02 kind file, which would reclassify nothing here because daily rows are only inserted by this file).

## Persisted route cursor
Table `character_bot_route` (`guid`, `guide_key`, `step`, ...). Clear for one guid with the bot logged out:
`DELETE FROM character_bot_route WHERE guid = <guid>;` then `.bots login <name>`. A level-90 bot keeps a persisted cursor (even on a side guide), so the ladder only runs once the cursor is gone.

## Slice data finding (important for the live import)
`import-routes.sh` with `build/guide-routes-486` FAILED in strict SQL mode: `Data too long for column 'guide_text'` (varchar(512)) and then `'raw'`. In the slice I widened `guide_text` to TEXT and set `GLOBAL sql_mode=''` (truncating import). The live import needs the same (a schema widening migration for the long Daily Guides text, or the compiler truncating) - NOT done here (tools/** off limits).

## Staging deviation
No bot at level 60-89 existed in the slice DB (levels 1-57). Used Everard (guid 10, lvl 57 -> `.character level` 90) and Trailbot (guid 6, lvl 40).

## Evidence (Bots.log; `observe logs` reads Server.log, post-cap lines are in Bots.log)
- kind counts: zone 167, side 495, daily 216 (postcap486.check PASS).
- A (zone on): Everard (90) cursor -> `Midnight (80-90)\Full Zones (Story + Side Quests)\Voidstorm (Full Zone)` kind zone; Trailbot (40) -> `Classic (1-70)\Kalimdor\Feralas (15-70)` zone; no `post-cap ladder` line for either.
- B (zone disabled): `Bot 'Everard' post-cap ladder: rung daily -> 'Daily Guides\Midnight (80-90)\Twilight Highlands World Quests'`, then `Bot 'Everard' step 1/2/3 travel estimate ...` and `step 3 travelling by taxi`.
- C (daily disabled): `rung daily empty`, `rung reputation empty`, `rung side -> 'Leveling Guides\Midnight (80-90)\Extra Storylines\Lorewalking'`.
- Health: worldserver RestartCount 0, 0 SIGSEGV/Assertion in Server.log (the only "crash" hits are spell-script names).

## Left
Wire the daily derivation into import-routes step 5 (main session); widen guide_text/raw before the live import; raiding (#603) and the other rungs (#604).
