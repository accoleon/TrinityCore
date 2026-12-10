# Nek'zali the Soulcoiler: Possession Barrage, Essence Rend dispel, raid cooldowns

Wing 1 raid finder (LFGDungeons 3316), DungeonEncounter 3470, map 3004. Rosters from run 32's `wing1-a*.stage`
under fresh names (`wing1-aw` .. `wing1-bf`); `wing1-be`/`wing1-bf` are the acceptance pulls (encounters 9, 10,
binary d11c4ae08f), `wing1-bc`/`wing1-bd` the pulls before the dispel-wait bound (encounters 7, 8, binary 657f9b6358).

- `wcl_barrage_dispel.py` -> `wcl-barrage-dispel.{txt,json}`: retail Barrage taunts, boss distance from the well, Essence Rend dispel timing and positions.
- `healer_cd_talents.py` -> `healer-cd-talents.txt`: retail take rate of the healer raid cooldown talents.
- `pull_notes.py <sqlite> <encounter> --log <Server.log>` -> `pull-notes-N.{txt,json}`; `telemetry encounter N --wcl` -> `pull-encounter-N.{txt,json}`.
- `nekzali.check` -> `nekzali-check-pulls9-10.txt`.
- `dsl/`: the native healer rotation sources compiled into `2026_12_09_13_characters_healer_dispel_raid_cooldown_window.sql`.

| pull | result | boss from well, max per Barrage (yd) | melee in reach S1 | Rend dispelled/expired | S1 / Int / S2 (s) | energy at Int | deaths |
|---|---|---|---|---|---|---|---|
| run 32 p5 | wipe 340 s | 41-54 | 43.8% | 0/27 | 340 / - / - | - | 27 |
| run 32 p6 | kill 480 s | - | 82.5% | 0/18 | 132 / 152 / 196 | - | 1 |
| 7 (bc) | kill 462 s | 10.8 12.4 15.8 8.2 12.2 10.6 18.7 | 87.4% | 9/11 | 127 / 151 / 184 | 50 | 1 Latent Cultist |
| 8 (bd) | kill 532 s | 10.6 10.6 15.3 15.3 10.7 10.7 3.5 12.1 12.1 | 83.9% | 11/13 | 153 / 168 / 210 | 75 | 9 Latent Cultist + 1 Barrage, 519-530 s |
| 9 (be) | kill 469 s | 10.3 11.1 15.4 10.2 10.2 13.6 16.9 | 86.6% | 18/2 | 124 / 154 / 191 | 50 | 2 Latent Cultist, 457 s |
| 10 (bf) | kill 427 s | 11.1 15.4 15.4 10.2 10.2 13.6 12.5 | 87.0% | 17/1 | 132 / 127 / 168 | 50 | 0 |
