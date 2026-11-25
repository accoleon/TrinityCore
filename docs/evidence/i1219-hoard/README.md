# Item 1219 step 2: The Hoardmonger (241812, DungeonEncounter 3207) Normal abilities

Script `src/server/scripts/QuelThalas/DenOfNalorakk/boss_the_hoardmonger.cpp`, migration
`sql/updates/world/master/2026_11_25_11_world_den_of_nalorakk_hoardmonger.sql`. Party recipe: `con.sh`, `create.sh`,
`parties.sh` (one party), `gear90.sh`, `boss.sh`, `fight.sh` (login, park, place, pull). Check: `hoard.check` (18 PASS).

Final run (run 5), one party (Protection Warrior Ratank, Holy Paladin Raheal, 3 Frost Mage), level 90, Normal, no death:
- kill: `instance getbossstate 0 Ratank` -> `Boss id 0 state is 3 (DONE).`
- `server-lines.txt`: the script's own cast lines (Server.log); `timeline.txt`: telemetry `Combat.timeline.entry` rows
  (caster_entry 241812; instant casts - Spoiled Supplies, Resourceful Measures - have no cast bar and appear in server-lines only);
  `damage-pct.txt`: `Combat.damage.taken` from the boss, `original` as % of the target's max health.
- Raw windows: `RAW-WINDOWS.md`.

Timers: energy 0 -> 100 in 30 s (+1 per 300 ms) then Spoiled Supplies; Ravenous Bellow 6 s then every 30 s; Earthshatter Slam
16 s then every 30 s; Resourceful Measures at 90 / 70 / 40 % health, walking to the nearest unused pile (Bone, Meat, Mushroom in
this room); the ability a pile replaces is cast 5 s after Resourceful Measures. The repeats are proposals, not sniffed.
