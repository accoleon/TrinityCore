# i1464 raw windows

Raw files archived outside the tree (stacks/evidence-archive-2026-12-07/docs/evidence/i1464/):

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 86ff07d3a40807913a914ba4c5d8dfbe | the slice's bot event log (Palfix: staging, Travel.flight.leg, Guide.quest.accepted, Combat.death) |
| Server.log | 07359511bdab47d333b5f83512502c74 | worldserver log of the boot that ran run 3 |

Curated extracts in this set:
- run3-events.tsv - Palfix's guide, trip, flight and death events from the run 3 staging (17:21:30 UTC) to 17:25 UTC.
- run3-flight-landings.tsv - every launched Travel.flight.leg of Palfix since 17:14 UTC, its landing point and its distance to
  Qalashi Magmammoth spawn 99028465 (2260.87, 2354.88, 155.38) and to the nearest of the four Magmammoth spawns near the step.
  Rows before 17:16 UTC ran the first build (no evading-creature rule); run 3 starts at 17:21:30 UTC.
- accept-66044.check - the quest-log check after saveall.
