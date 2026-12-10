# Raw windows for the Nek'zali (DungeonEncounter 3470) raid finder set

Archived under `stacks/evidence-archive-2026-12-10/docs/evidence/i1723/` (not in the tree):

| file | md5 | covers |
|---|---|---|
| Server.log | 74a7202e8f000e9bf671d661eb3eb137 | boot on the final build: pulls (encounters) 8, 10, 11 boss script lines (`[3470 t=...]`) |
| Server.log.2026-12-10_16-35-20 | 2b1d4c3ec226378b0841bb22d1663e46 | encounter 7 (stage-two Possession Barrage broken by Leg Sweep 119381) |
| Server.log.2026-12-10_16-22-40 | 0fa50ce0ea98502002323572861231bf | encounter 6 |
| Server.log.2026-12-10_16-21-49 | 592eec3b90a4b8d12b02778b6a97ac24 | short boot window |
| Server.log.2026-12-10_15-42-35 | d73d089cabcad2af4af1800c21198355 | encounters 1-5 |
| bots-events.sqlite | 72cbe30ff094ebe8efed98e6f356ccdc | bot telemetry for every pull (the `telemetry encounter N --ref` source) |

Retail input for `scripts/retail_fits.py`: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run24-nekzali/wcl-raw/`.

## Second run (slice i1723b, branch slice/i1723b)

Archived under `stacks/evidence-archive-2026-12-10/docs/evidence/i1723b/` (not in the tree):

| file | md5 | covers |
|---|---|---|
| Server.log | 0b40a81f9e4ab33397e165b2fde20658 | boot on 99b9c1a302: encounters 1 and 2 (instances i1, i2), the `melee 10 s` account lines, Latent Cultist `circles the well` lines, Entwined Step |
| bots-events.sqlite | 634d30fcbfeb7895669691a14890467c | bot telemetry (`telemetry encounter N --ref` source; walk_out, taunt_return, tank_swap events) |

Retail input for `scripts/latent_cultist_orbit_*.py`: `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run24-nekzali/wcl-raw/`.
