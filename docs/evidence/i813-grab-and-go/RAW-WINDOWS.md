# i813-grab-and-go: raw windows

Archived under `stacks/evidence-archive-2026-11-10/docs/evidence/i813-grab-and-go/` (slice `slice-i813`).
Each restart rolled `Bots.log` / `Server.log`; a file named `<log>.<UTC stamp>` holds the boot that ended at that stamp.

| file | md5 | window |
|---|---|---|
| bots-events.sqlite | 51723d4bef0d10a34ffbaf264df9befa | every event of the run (`sqlite3 -readonly`) |
| Bots.log.2026-11-11_05-43-11.gz | a292bbcf08e211d9f07437fb9c18f3f2 | acceptance 2 (Grabpal, Grabrog, Grabhun grabs) |
| Bots.log.2026-11-11_05-55-18.gz | fe623a0ef324a18605fb558d9c66cadf | acceptance 3: Grabpal after_grab (853, 642, fight_back), Grabrog after_grab (2983, 2094, out_of_combat) |
| Bots.log.2026-11-11_05-57-34.gz | 2cc3af78a69004a2d3030377cc8c4732 | acceptance 3: Grabhun after_grab (186257, 5384, out_of_combat); Feign Death left it lying 28.9 s (before the stand-up fix) |
| Bots.log.2026-11-11_05-59-10.gz | 21e19133a12a407f9202bbf3c0a13db5 | acceptance 3: Grabhun after_grab with the stand-up fix (5384, `stands up from Feign Death`) |
| Bots.log.2026-11-11_06-07-52.gz | f3eab326872eebb19cdc2e448dd0e1e4 | acceptance 4 first run: four break-offs, the deaths fail the step first (`step_kills_bot`) |
| Bots.log.2026-11-11_06-10-36.gz | dd33fd20ce0d2280eac19694e25f56fc | acceptance 4: two break-offs, walk back, `step 141 (click) fails: broke off 2 time(s)` |
| Bots.log.2026-11-11_06-15-19.gz | 2a65ba86aeade8ab93941fad6e90d465 | acceptance 5: counterfactual (grab_and_go mapped to lowest_health_in_reach) |
| Bots.log.gz | 1dd5c197efeebf03eb96342abb100e13 | final boot (mapping restored), `boot.check` |
| Server.log.gz | fe986d14a8419620603fbdd230141865 | final boot: `Loaded 4 bot target block mapping(s) (0 refused)` |

## Rerun on 039cd0d27e

Archived under `stacks/evidence-archive-2026-11-11/docs/evidence/i813-grab-and-go/rerun/`.

| file | md5 | window |
|---|---|---|
| bots-events.sqlite | 245eb93d1f8ebe9c7b6fff6ece15f1a8 | every event; runs 12 (check 2), 13 (check 3), 14 (check 4) |
| Bots.log.2026-11-11_07-42-26.gz | 86cec009df81556c23a97762ca71697f | checks 1-2: boot, Grabpal vs Archduke Calcinder |
| Bots.log.2026-11-11_07-49-47.gz | f6a54a5e282565224db68704ad93afae | check 3: 42677 elite, two break-offs, `step_break_offs` |
| Bots.log.gz | b7336d1492e4cfae782bac2613b6bc84 | check 4: Grabrog after_grab with 2 attackers, no Vanish; vplan 3 |
| Server.log.2026-11-11_07-42-26.gz | 600ed40006e7a6a817ae419a84124eb3 | check 1 boot: `(0 refused)` |
| Server.log.gz | 334060a2482ecc3ba455e7ee5974faa3 | final boot (42677 restored): vplan 1 |
