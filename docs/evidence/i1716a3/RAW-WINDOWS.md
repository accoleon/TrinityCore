# i1716a3 raw windows

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-11/docs/evidence/i1716a3/bots-events.sqlite | 3e02f3d02d7d1c2d94c2713cb6f57e94 | the slice's bot event log for every pull (encounters 1-13); `Combat.metrics.spellhit`, `arcane_read`, `clearcasting_gain`, `Combat.rotation.cast*`, `Combat.avoid.hazard`, `Combat.target.spread` rows |

Pulls (encounter id, roster suffix): 0 = 1 a (baseline 01c37f5f1d), 1 = 3 b, 2 = 5 c, 3 = 6 d, 4 = 7 e, 5 = 8 f,
6 = 9 g, 7 = 10 h, 8 = 11 i, 9 = 12 j, 10 = 13 k. `tools/` holds the read-only readers run against that file:
`summ.py <db> <encounter> <bot>` (casts a minute, Barrage by Salvo, Touch of the Magi explodes), `gaps.py` (idle gaps
and the cast/hazard lines inside them), `barr.py` (Barrage by moving and Salvo), `ae.py` (Arcane Explosion moving or
still).
