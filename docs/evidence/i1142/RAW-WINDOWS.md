# i1142 raw windows

Archived under `stacks/evidence-archive-2026-11-20/docs/evidence/i1142/`:

| file | md5 |
|---|---|
| bots-events.sqlite | a2d97b2df03e3e32b241b951854f0dac |
| Server.log | 5d2494f9d0635d147b08d1c015056a73 |
| Bots.log | a9ea11ab85c087fcc26020ec754bed61 |
| end-samples.txt | f153fa821db9885dabc017cb61897ef8 |
| bots-events-dryrun-first-design.sqlite | 621c0997c396c839303a5e033342377d |

The run is `run_id = 6` (build f6d03ee17279: the rows are written from the combat log packets). Six all-bot Stockade parties entered map 34 at
t = 1795223389259..1795223394222 (ms); `python3 -I analyze.py bots-events.sqlite 6 600 --pool-left 912.24 --pool-at 1795224017826`
produces `analysis.txt` (with `--acceptance`: `acceptance.out`). The queue was switched off (`reload config`) at ~600 s, which ended the six
runs at t = 1795224019319 (Combat.metrics.run rows, 625-630 s after entry). `end-samples.txt` is the `.bots aura Zitkbrew 12427x` sample
(Light Stagger effect 1 = 912.24 at 1795224017826).
`bots-events-dryrun-first-design.sqlite` (run_id 3) is the first design of the rows (a scratch through the damage calculation, with
before_mitigation and armor_mitigated); it is kept for the one fact the packet-based rows cannot show: the 124255 ticks are reduced by armor
(row: before_mitigation 23, armor_mitigated 3, after_armor 20).
