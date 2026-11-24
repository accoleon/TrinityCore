# Item 1184 raw windows

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-2026-11-23/docs/evidence/item-1184/bots-events.sqlite` | `4cc4280aed09296d6e6162b27aabc7cc` | the slice's event db (`.backup` of `logs/worldserver/bots-events.sqlite`) over the whole run |

Code per window (event `t`, UTC ms):

- `t` < 1795504054105: commits 6d8a853d45 / a2a105659c (the verb test, the hold through a fight, the timers) - waves Wa, Wb, Wc.
- `t` >= 1795504054105: commit 848fee56cd (plus the hold switch and `Bot.Approach.MaxDetours` = 8) - waves Wd, We, Wf, Wg.

The curated readings in this set (`copies.txt`, `seesaw-*.txt`, `perf-windows.txt`, `forced-fight-Wbdkorc.txt`) are produced from
that file by `copies.sh`, `seesaw.py` and `perf.py`; `seesaw-before-run4.txt` reads
`stacks/evidence-archive-2026-11-23/docs/evidence/item-1178/run4/bots-events.sqlite`.
