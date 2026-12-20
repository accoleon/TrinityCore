# i1903cd: Arms survival at the first +24 stand, melee spot, Arms crit, Earthwhisper Tender kicks (item 1903)

Base: slice/i1903ca, then rebased onto slice/i1903cb (Earth Bolt cadence 2.5-4.7 s, SmartAI no-target retry) before wave 3.
Staging: i1903ca's `den-key24.stage` / `den-key2.stage` as is (`den-key24.stage`, `den-key2.stage` here), fresh suffixes,
9 +24 parties and one +2 copy per wave, no GM command. Baseline: i1903ca waves 2-4 (run_id 6-8 of its archive).

| wave | run_id | build | +24 | +2 |
|---|---|---|---|---|
| 1 | 2 | 623d54a7a63: chain focus prefers the stack on the tank; far guard only to the stand tagger; Arms Battle Stance | ja-ji | jj |
| 2 | 3 | 226aa928cd1: + far guard only once the tagger is back from its tags and the caster is within 20 yd | ka-ki | kj |
| 3 | 4 | 6211aae10ec (on slice/i1903cb): + the healer kicks a damage cast no other kicker takes | la-li | lj |

Readers: `arms_recap.py` (Arms damage taken by source, last 8 s before death, Arms-tank distance, creature swings per
victim, defensives), `ref_arms.py` (reference Arms damage taken, healing, defensive uptime, position against the tank:
`ref-arms.txt`), `ref_crit.py` (reference crit by buff: `ref-crit.txt`), `spot.py` (Cleave/Swipe hits per cast by distance
to the tank and why), `kicks.py` (Tender casts begun/interrupted/completed per stand window, `--run` whole run). Tables:
`arms-recap-*.txt`, `spot-*.txt`, `kicks-*.txt` (`-ca-*` = i1903ca baseline), `stand24-waves.txt`, `audit/`.
Results are in the item 1903 run report.
