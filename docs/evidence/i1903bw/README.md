# i1903bw: stand cooldowns as rotation data, wipe recovery to a reset pack, tank sustain at the first stand (item 1903)

Base: `slice/i1903bv` rebased onto `bots` 082979b6ef8. Staging: i1903bv's `den-key24.stage` / `den-key2.stage` as is
(`den-key24.stage`, `den-key2.stage` here), fresh suffixes per wave, no GM command. Each wave: 8 concurrent +24 parties and
one +2 copy. Two-letter suffixes cut the base name to 12 characters (`Saedragliaab`); the readers do the same.

| wave | run_id | build | +24 | +2 | tables |
|---|---|---|---|---|---|
| 1 | 3 | f345124d59b (stand_ms rotation holds, wipe point clear of the wiped pack's homes + reset hold, in-reach stand target) | a-h | j | `wave1-*.txt` |
| 2 | 4 | ca0d0ccd26e (+ wipe point clear of nearby creatures and patrol paths; in-reach target while the chain fights on) | k-r | s | `wave2-*.txt` |
| 3 | 5 | 9d0ba4e4cb8 (+ the puller faces the pack while it closes at the stand) | t-z, ab | ac | `wave3-*.txt` |
| 4 | 6 | 9d82a94f4ac (+ Invoke Niuzao's 40% share of the Stagger ticks, its aura held 25 s) | ad-ak | al | `wave4-*.txt` |

Readers: `stand_check.py DB RUN SUFFIX...` (stand, tank health per 5 s, lust, the stand cooldowns from the rotation's own
casts at the stand and in the gather), `recovery_check.py DB RUN SUFFIX...` (wipe point, hold, resume, re-pull, deaths and
kills after it), `stand_sustain.py DB RUN SPAN SUFFIX...` (tank intake per creature, front/behind melee, healing received by
spell over the stand), `ref_stand_sustain.py [STAND_S] [SPAN_S]` (the reference tank over its first stand 31-46 s:
`ref-stand-sustain.txt`); `bv-wave*-sustain.txt` = the same reader over i1903bv's waves. `audit/` = 
`docs/evidence/i1903-audit24/audit24.py` over waves 1-2 and 3-4 (16 +24 parties each).
Results and the open terms are in the run report of item 1903 (roadmap).
