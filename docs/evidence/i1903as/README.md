# i1903as: spec gaps against the reference Hoardmonger fight, offline fixes and two staged +2 runs (item 1903)

Base: bots 5ee1be84b55 (slice/i1903aq landed). Staging: `../i1903ai/den-key2.stage`, one +2 party per build, through The
Hoardmonger. Round 1 (`--suffix c`, build 46c16ff7431) measured the first fixes; its readings found two more defects, fixed
in round 2 (`--suffix d`, build ca3121f68537). The two rounds ran one after the other because they are different builds.
Parties a and b were staged before a logger restart and a DSL change and were parked mid-route; their data is not used.
Slice loggers `spells.{rogue,monk,druid,dmgcalc}=2`, `spells.cast.hoardmonger=2`. Boot: `boot.check` 62/62
(`boot-check.txt`), `round2.check` 4/4 (`round2-check.txt`). Reference: report Rq8vjW6TXLaMwYPA fight 1, The Hoardmonger
window 278.7-515.1 s (`i1903q-ref-hoard.json`, `i1903q-ref-casts.json`, slice/i1903q's RAW-WINDOWS.md).

## Readers

- `prehit_taken.py`: i1903ai's `prehit_boss.py` reading DmgTaken `out` instead of DmgDone `post`. The reference's
  `unmitigatedAmount` carries the target-side taken modifiers (Fazed 441224, Mystic Touch, Sabertooth 391722, Colossus
  Smash), so the old reader put every spec 5-13 % low on the boss (`prehit-done-*.txt` is the old reader for comparison).
- `hit_telemetry.py`: per hit after armor from the telemetry damage events, normal and critical hits together (critical
  share printed on both sides). It holds what neither log line holds: the Ferocious Bite / Ravage energy multiplier
  (`spell_dru_ferocious_bite` sets the hit damage after both lines) and the rolling periodic carry (added at the tick,
  SpellAuraEffects.cpp `_rollingPeriodicAmount`). The i1903aq per-hit readings of Ravage 0.33, Ferocious Bite 0.60 and
  Deep Wounds 0.27 were these reader gaps, not damage.
- `census.py`: casts per minute; the reference's Pistol Shot is counted per volley (Warcraft Logs logs each Fan the Hammer
  bullet as a cast: 78 "casts" = 26 volleys of 3).
