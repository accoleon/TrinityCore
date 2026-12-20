# i1903cb: Razor Dive cadence, Den caster ranges, Restoration Healing Wave targets (item 1903)

Base: slice/i1903bz 7e425775bae. Staging: `den-key24.stage` / `den-key2.stage` = i1903bz's as is, fresh suffixes, no GM
command. `Bot.EventLog.TrackedAuras` adds 1271545 (Warding Incense) and 1295147 (Lustrous Gleam) in the slice conf.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 4 | 064799b1468 (SmartAI cadence diagnostic only) | ea-eh | ei |
| 2 | 5 | 919f2b62a5b (+ no-target retry, Razor Dive 50 yd / Earth Bolt 40 yd random target, Earth Bolt 2.5-4.7 s) | fa-fh | fi |
| 3 | 6 | 01c991d9dcc (+ Restoration Healing Wave to members other than the tank) | ga-gh | gi |

Readers: `sai_cadence.py LOG [ENTRY...]` (per creature casts per engaged minute and per minute with two or more players on
its threat list, first cast, interval, no-target fires, refusals), `razor_stand.py DB RUN 32 SUFFIX...` (Razor Dive bleed
on the party from the first stand), `healer_spells.py DB RUN 32 SUFFIX...` (healer by spell, party damage taken, mana);
i1903bz's `healer_stand.py`, i1903bx's `stand_check.py`; `audit/` = `docs/evidence/i1903-audit24/audit24.py` over the
eight wave 3 +24 parties. Tables in `tables/`; results in the run report of item 1903.
