# i1903ca: guard lane at the guide stand, Slayer's Strike from Cleave, Outlaw swing rate, Jackpot reader (item 1903)

Base: slice/i1903by 2bc2a06c0ad. Staging: i1903by's `den-key24.stage` / `den-key2.stage` as is, fresh suffixes, 9 +24
parties and one +2 copy per wave, no GM command. Baseline: i1903by waves 2-3 (run 6 of its archive).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 5 | c3994493187: guard casters more than 10 yd from a party stand's spot get no guard order | fa-fi | fj |
| 2 | 6 | 81fb63d5f8d: + Cleave targets past melee reach roll Slayer's Dominance, strike to the victim; guard_caster stand_yd/off_stand rows | ga-gi | gj |
| 3 | 7 | 517bd55deaf: + stand pack anchored on the wait point (gather) / tank (fight); Slayer's Strike falls back to the nearest attacker in reach | ha-hi | hj |
| 4 | 8 | 37a895077c7: + one far guard caster keeps a guard (the held one, else nearest) | ia-ih, ik | ij |

Files: `stand24-waves.txt` (stand24.py, all waves against i1903by w23 and the reference), `audit-<wave>/` and
`audit-by-w23/` (audit24.py), readers `extract_by.py`, `stand24.py`, `audit24.py`, `stand_check.py` (i1903by's), and
`ss2.py` (Cleaves followed by a Slayer's Strike, Slayer's Strike per combat minute), `swing.py` (Outlaw white swings per
second while alive in the stand window, median gap per hand), `guard.py` (guard-order attacks per party around the stand),
`surv.py` (tank death after the stand).

Results are in the item 1903 run report (roadmap).
