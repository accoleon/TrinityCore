# Item 1219 step 2: Sentinel of Winter (244100) Normal abilities

Code: `src/server/scripts/QuelThalas/DenOfNalorakk/boss_sentinel_of_winter.cpp`; world rows:
`sql/updates/world/master/2026_11_25_12_world_den_of_nalorakk_sentinel.sql`.
Staging: `parties.sh` / `create.sh` / `gear90.sh` / `boss.sh` / `con.sh` (step 1's recipe, one party per run via `P=Rd`; a killed boss
locks the party to its instance, so every fight needs five new bots). Run: finder party (`Bot.Dungeon.QueueWithoutPlayer = 1`,
`DungeonId = 3051` in the slice's bots.conf) in map 2825 Normal, then `boss.sh` places it at the boss.
Acceptance: `acceptance.check` (22 PASS, `observe i1219-winter check`); `runs.txt` (console readings, damage per ability as % of max
health, deaths); `server-lines.txt` (casts, summons, Snowdrift, Frozen Tempest ticks); raw windows in RAW-WINDOWS.md.

Timers (opening 7/13/25/50 s from LittleWigs/DBM; the repeat is proposed, not sniffed): Glacial Torment 7 s, Raging Squall 13 s,
Shattering Frostspike 25 s, Frozen Tempest 50 s; after a Frozen Tempest (4 s cast + 8 s aura = 12 s) the same four timers run again
from its end, so one cycle is 62 s. An ability whose timer falls inside another cast waits for the cast to end (1 s retries).

Areatriggers (spell effect 179 reads `(EffectMiscValue, IsCustom = 0)`, so the rows are IsCustom 0; no DB2 AreaTrigger row exists):
37676 Snowdrift (5 yd sphere), 40573 / 37817 Frozen Tempest eye (10 yd sphere), 43142 Frozen Tempest storm (40 yd sphere).
Which of 40573/43142 is the eye and which the push is a reading of the journal text, not sniffed: the 10 yd sphere is the eye
(players outside it get 1297749), the 40 yd sphere pushes every player inside it once a second (4 yd/s knockback, none in a Snowdrift).
