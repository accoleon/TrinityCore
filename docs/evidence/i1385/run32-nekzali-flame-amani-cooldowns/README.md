# Run 32: Nek'zali the Soulcoiler (DungeonEncounter 3470), raid finder wing 1, slice i1385ap

- `wcl_flame_amani_cds.py` -> `wcl-flame-amani-cds.json`, summarised by `wcl_findings.py` -> `wcl-findings.txt`: 11 retail raid finder kills.
- `pull_notes.py <bots-events.sqlite> <encounter>` -> `pull-notes-N.txt/json`: stages and energy, Soulcoil Rite by source, Restless Amani at the well, Hungering Pyre, Essence Rend, raid cooldowns (the `encounter_note` rows), group cooldown claims, Slithering Flame hits, deaths by spell, stand samples (melee and tank in reach of the boss).
- `pull-encounter-N.txt/json`: `tools/telemetry/telemetry i1385ap encounter N --wcl`.
- `telemetry-encounter-notes.patch`: proposed patch for root `tools/telemetry/telemetry` printing the `encounter_note` rows in `encounter`.
- `dsl/`: the seven healer rotation files with the raid cooldown rules (compiled into `sql/updates/characters/master/2026_12_09_12_characters_nekzali_raid_cooldowns.sql`).
- `wing1-ar/as.stage` (round 1), `wing1-at/au.stage` (round 2): run 29's rosters under fresh names.
- `nekzali.check` / `.check.out`: boot 2 (pulls 5-6).
