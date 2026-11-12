# Raw windows (archived outside the tree)

Archive: `stacks/evidence-archive-2026-11-12/docs/evidence/travel-rename-843/`

| file | md5 | what |
|---|---|---|
| `bots-events.sqlite` | f2ac8fc9dadadbe501c568db70516a34 | the slice's event store after runs A (boot of 96d50622ce) and B (boot of 06ec2cd1ca), the key counterfactual stages K0/K1 (`.backup` copy) - the input of `ab_compare.py` with `marks.tsv` |
| `Server.oldkey-boot.log` | 431af50d31c21e8aa10855f9d067c33f | Server.log of the boot with only `Bot.Travel.Enabled = 0` in bots.conf (the one renamed-key WARN) |
| `Bots.oldkey-boot.log` | 0e0d234c3c159a90016e94a60931c7e1 | Bots.log of the same boot (K1 T1 opens its trip) |
| `check-fast.log` | 356f32c0fe680c8f5947f8e1c743418c | `./check.sh --fast` output |
| `bots-events.runC.sqlite` | 75c22ef38cc88ef0e46434f03f4aa739 | the store after run C (boot of 3c1a0e173d, run_id 7; `.backup` copy) - the input of `ab_compare.py` with `marks.tsv` for `A C` |
| `bots-events.runD.sqlite` | dc062c41df81ebd9a0cb278f71b58f4d | the store after run D (boot of bd69dd5c6f, run_id 9; `.backup` copy) - the input of `ab_compare.py` with `marks.tsv` for `A D`, and of the segment query (`segment_spans.out`) |
