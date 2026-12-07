# i1464 raw windows

Raw files archived outside the tree (stacks/evidence-archive-2026-12-07/docs/evidence/i1464/):

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 93f6ea4e60cc82cfe0ff6e80f682680b | the slice's bot event log (Palfix: staging, Travel.flight.leg, Guide.quest.accepted, Combat.death) |
| Server.log | 1debc35eda1c0d3fe5d5049703d56179 | worldserver log of the boot that ran run 5 |

Curated extracts in this set:
- run3-events.tsv, run4-events.tsv, run5-events.tsv - Palfix's guide, trip, flight and death events from the run 3 (17:21:30 UTC) and run 4 (17:26:31 UTC, binary 99764b344f) and run 5 (17:29:23 UTC, binary f319989aa9: Guide.quest.starter_skipped) stagings.
- flight-landings.tsv - every launched Travel.flight.leg of Palfix since 17:14 UTC, its landing point and its distance to
  Qalashi Magmammoth spawn 99028465 (2260.87, 2354.88, 155.38) and to the nearest of the four Magmammoth spawns near the step.
  Rows before 17:16 UTC ran the first build (no evading-creature rule); run 3 starts at 17:21:30 UTC.
- accept-66044.check - the quest-log check after saveall.
