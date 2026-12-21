# i1903cc: gather burst on the stacked pack, gather damage hold, gather movement pacing, census rows (item 1903)

Base: `bots` f8afd7729ad. Staging: i1903bz's `den-key24.stage` / `den-key2.stage` as is, fresh suffixes, no GM command.
Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1 (`../i1903-gather24` on main: `gather.md`, `ref-gather.json`).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 2 | 090073cf970 (pack_stacked gate, gather hold, walk pacing, census rows) | fa-fi | fj |
| 2 | 3 | + Feral Frenzy row behind pack_stacked, Arms stance rows | ga-gi | gj |
| 3 | 4 | + Brewmaster Leg Sweep restored | ha-hi | - |
| 4 | 5 | wave 3 + Expel Harm at 80 percent (test, not kept) | ia-ih | - |

Readers (copies of `i1903-gather24` / `i1903-audit24`; `wcl.py` from `i1903-survival24`): `ours_extract.py` (now counts the
walk's movement abilities, `encounter.move_ability` rows, as casts), `gather.py`, `aoe_timing.py`, `audit_extract_ours.py`
(optional run filter) + `audit24.py`; new: `burst_gate.py` (per party: stand, collapse row, each burst cast's time and
creatures), `burst_summary.py` (pooled first burst per gather), `survival.py` (tank alive at the stand +15/+30 s, tank deaths
in the gather). Tables in `tables/` (`waves12-*` = waves 1-2 pooled), audit in `audit/`.
Results, census and open terms: the run report of item 1903.

## Round 2: bisect of the first-gather tank survival, per-role hold, tagger (rebased onto `bots` 7cbcccbf3b7)

18 +24 parties (`den-key24.stage`, fresh suffixes) and one +2 copy (`den-key2.stage`) per wave; first gather (chain 12) read
with `survival.py` (now: tank health at the stand, tagger per party) and `tankheal.py` (new: the tank's damage taken by source
and healing received in the first 20 s of the gather, the healer's distance). Baseline i1903bz: run_id 5/7/9 of its archive.

| wave | run_id | build | +24 | +2 | tank dies in the gather | tank health at the stand (median) | begin -> stand (median) |
|---|---|---|---|---|---|---|---|
| i1903bz | 5,7,9 (bz archive) | - | 24 | - | 5/24 | 73% | 20.6 s |
| 5 base | 7 | 7ec5f8f1461 (rebased tip: pacing + hold + Leg Sweep) | ma-mi, na-ni | mj | 10/18 | 59% | 21.7 s |
| 6 A | 8 | 3c5a9b5bafd (`bisect/i1903cc-a`): walk pacing reverted | oa-oi, pa-pi | oj | 5/18 | 43% | 19.8 s |
| 7 B | 9 | fbdba95eb76 (`bisect/i1903cc-b`): members' gather hold reverted | qa-qi, ra-ri | qj | 8/18 | 58% | 23.4 s |
| 8 final | 10 | ee94c102ad6: pacing reverted, per-role hold, Pistol Shot tagger first | sa-si, ta-ti | sj | 8/18 | 49% | 20.8 s |

Earthwhisper Tender Earth Bolt 1241214 on the tank in the first 20 s of the gather (mean per party, `tankheal.py`): i1903bz
459-596k (1.7-1.9 hits), this round 788k-996k (2.5-3.3 hits) in every wave: the Earth Bolt cadence of i1903cb (2.5-4.7 s)
landed in `bots` after i1903bz. The tank casts Spear Hand Strike 2 times in 19 parties' first 20 s of the gather (wave 8).

Tables: `tables/wave5-base-*`, `wave6-A-*`, `wave7-B-*`, `wave8-final-*` (`-survival`, `-tankheal`, `-burst-summary`,
`-gather`); `audit-final/` (`audit24.py`, wave 8). The waves 5-7 ran ~10 min each (the next build restarted the server);
wave 8 ran ~25 min, so route pull 10 counts compare only within wave 8.
