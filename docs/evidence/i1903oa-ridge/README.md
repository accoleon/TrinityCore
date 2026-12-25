# Freeing casts at the landing of Glacial Tomb 1241464, +20, 16 keys from The Hoardmonger 241812 to the ridge's Avatar 241869

Result: **fail**. One wave of 16 keys on one build (`8829649082c9`), telemetry run 5. `before`: the wave of set `i1903nz-ridge` (run 2, `9d11d58d1059`), same parties and stage.

| pass condition | before | this wave | logs |
|---|---|---|---|
| first freeing cast at most 2 s after the landing, in the median | 4.1 s over the 48 of 102 waves with a cast; 14 waves within 2 s | met: 74 of 100 waves within 2 s, 85 with a cast | 8 of 23 waves within 2 s |
| tombs nobody damaged, share of the living members' tombs | 12% | 22%; **by route not met on two**: blood 27.3% to 28.0%, 24460440 19.5% to 20.0%; met on 23320902 13 to 7, 23351536 18 to 0, 24953478 22 to 0 | 12% |
| dispels in the 6 s after a Cryo Surge, share of the logs' rate (0.8) | 0.91 | met: 0.90 | 1 |
| keys without a Pulverize 1240280 hit off the tank (14) | 10, 10 hits | **not met**: 11, 6 hits | - |
| deaths (at most 10) | 34 | **not met**: 16 | - |

- The Avatar died on the first try in 14 keys (before 15). Both failures are route 23351536 (`tables/wipes.txt`), whose median time rose from 1.40 to 2.05 of its log.
- One wave a side: the five logs hold 23 waves, the route shares above rest on 15 to 30 logged tombs, and the older wave `i1903nv-ridge` had 26 deaths and 9 clean keys.
- The wave's build also cast Shimmer 24 times and Ice Cold 3 times to end a root, which neither does; the branch's tip no longer does. That tip has played no key.
- The driver `mplus-run play` stopped at its 600 s wait for the stage, which took 860 s; the parties played on, and the files were archived by hand. `--no-verify`: the staged bots were not compared with the logged players.
- `tables/catalogue.md`: what ends a root. `tables/client-data.txt`: its client data. `before-*`: the same reader on the earlier wave.
- `readers/NAME.py DB RUN`, from `readers/`. `tombs.py` counts a living member with no struck tomb as undamaged, and a wave begins at its first 1 s sample. `answers.py` and `trapped.py` do not read `dispel_cast` rows, the event of an assigned dispel; `cryo.py` does.
- `RAW-WINDOWS.md`: the raw files.
