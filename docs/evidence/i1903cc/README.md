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
