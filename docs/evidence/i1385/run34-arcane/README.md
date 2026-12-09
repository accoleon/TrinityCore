# Run 34: Arcane Mage Clearcasting sources and Sunfury hero talents (slice i1385ar)

| file | what |
|---|---|
| `wcl_cc_sources.py` / `wcl-cc-sources.txt` | retail: every Clearcasting 263725 gain of the 10 lowest ranked Arcane mages on Nek'zali (encounter 3470, Raid Finder) classified by source, per minute; a `refreshbuff` logged at the same ms as a spent or gained stack is not a gain |
| `wcl_cast_cc_rate.py` / `wcl-cast-cc-rate.txt` | retail: share of Prismatic Bolt / Arcane Barrage (with and without Arcane Soul) casts with a Clearcasting gain at the same ms; Spellfire Sphere gains per damaging cast |
| `wcl_cc_trace.py` | retail: one player's event trace over a window (casts, Clearcasting, Meteorite, Missiles waves) |
| `dummy-before.stage` / `dummy-after.stage` | the mage alone at the Raider's Training Dummy (spawn 850249), run 31's gear and default build |
| `dummy-before.txt` | binary c1dc6a9954 (bots tip): `dummy_mix.py` (run 31 set) over 180 s, then `cc_mix.py` (base rolls + Arcane Surge / Touch of the Magi casts) |
| `dummy-after-1-splash-on-primary.txt` | binary 9ef9d3d87b: the change before Prismatic Bolt's splash 1295939 left out the primary target |
| `dummy-after.txt` | binary dd113bf30f: the change with the splash fix; `cc_mix.py` reads the `clearcasting_gain` rows by source |
| `cc_mix.py` | Clearcasting gains per minute by source and the cast rates of a bot's dummy window |
| `wing1-ar.stage` | run 31's wing 1 roster under the suffix `ar` (Wgmagear is the Arcane mage) |
| `pull-encounter-*.txt` / `.json` | `telemetry i1385ar encounter N --wcl` of the organic Nek'zali pull |
