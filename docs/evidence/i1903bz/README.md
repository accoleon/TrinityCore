# i1903bz: Warding Incense at the stand, Liquid Luster, Skull Bash outcome rows, Razor Dive and healer reads (item 1903)

Base: slice/i1903bx 580d7be7bc9 (Brewmaster stand rows, Razor Dive players only). Staging: `den-key24.stage` /
`den-key2.stage` = i1903bx's with the reference's combat potions (Liquid Luster 271886 for four, Potion of Recklessness
241289 for the Feral), fresh suffixes, no GM command.

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 5 | bf525e59ab1 (boon at the stand, Liquid Luster script, line-of-sight diagnostic) | a-h | j |
| 2 | 7 | 804635df68a (+ SPELL_INTERRUPT_NONPLAYER rows dropped, every SmartAI cast result logged) | k-r | s |
| 3 | 9 | 9e239a0fd30 (+ the mechanic hold's auras logged) | t-z, ab | ac |

Wave 1 has no Warding Incense aura rows (`Bot.EventLog.TrackedAuras` lacked 1271545 until wave 2; the stat dump of
party h shows it). Readers: `boon_check.py DB RUN SUFFIX...`, `healer_stand.py DB RUN WINDOW_S SUFFIX...`,
`razor_dive.py DB RUN...`, i1903bx's `stand_check.py`; `audit/` = `docs/evidence/i1903-audit24/audit24.py` over the 24
+24 parties. Tables in `tables/`; stat dumps `tables/bots-stats-wave3-ab.txt` (in combat, Bloodlust, Lustrous Gleam up)
and `bots-stats-wave1-h.txt`. Results and open terms: the run report of item 1903.
