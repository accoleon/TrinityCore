# i1903tim: where the keys lose seconds against their logs

Read from the archives of i1903zbc-set22 and i1903zbd-set22. No server run, not compiled.

## Seconds by phase, log beside its keys (`mplus-compare kills --more-refs run:<log> --party ...` on zbd.sqlite)

| phase | 26218741 log / ours | 27700909 log / ours | 27915621 log / ours |
|---|---|---|---|
| second gather: last kill to begin | 0.7 / 26.8 | 17.1 / 27.7 | 7.5 / 11.9 |
| snow field: last kill to begin | 12.6 / 29.3 | 15.9 / 12.3 | 14.2 / 11.4 |
| snow field: begin to end | 122.2 / 145.0 | 111.6 / 111.7 | 116.6 / 148.7 |
| snow field 2: begin to end | - | 71.8 / 124.8 | - |
| ridge: last kill to begin | 20.2 / 48.5 | 27.1 / 25.0 | 20.7 / 25.6 |
| Sentinel of Winter | 182.0 / 227.4 | 178.9 / 217.6 | 223.2 / 239.3 |

## Rows read

- Curious Yearling 11000506, zbd ab and af: `tag_late` at 33.0 and 26.0 s; fetched alone 95 to 105 and 94 to 106 s.
- ab: `owner.refused owner:kick asker:run caller:chain_tag count:300 held_ms:6623`, 24.6 to 31.3 s, one creature left to tag.
- `patrol_pass` for Spirit of Hunger 11000565 before the second gather: zbd ab 25.0, al 36.7, an 21.0 s; zbc ad 16.9 (at 354 s), al 40.0, an 10.3 s.
- `ride_refused party_lags`, 29 rows in zbd (22 of them on the way to a pull): a healer began a drink 260261 within 5 s of 20; ae at 100 s: the drink's aura 1291791 from 100.0 to 120.0 s.
- `pace.ride refused`: 103 rows, all of Druids (corrected before this run).
- Passage 5 of log 26218741 (17 s of calm at the end of 8.1 s of walk), `hazard_ms`: ab 33248, af 33210, aj 33322, an 23960.
- ak: the planner's cut (`parts_extra_s` 47.5, `whole_kill_s` 113.5, death chance 28 %); then Frostfangs 12195062 to 12195064
  deferred at 775.8 s and skipped at 825.0 s (`a patrol notices the puller on the way`: Glacial Revenants 12195069, 12195070), fought alone 878.9 to 917.6 s.
- Rune of Unleashed Fire as a heal: percent heals (aura 20) sent no proc in `HandlePeriodicHealAurasTick`; Slice and Dice's 426605, Crimson Vial
  185311 and Frenzied Regeneration 22842 are such heals, and the runes' proc mask 2446608 holds the helpful periodic flag 0x200000.
