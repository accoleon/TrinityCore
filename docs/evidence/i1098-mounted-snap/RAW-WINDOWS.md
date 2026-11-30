Raw events db archived at stacks/evidence-archive-2026-11-29/docs/evidence/i1098-mounted-snap/bots-events.sqlite (repo-root relative), md5 8e8839371f13aa632dee36a48d31a6ba

Acceptance read (Travel.surface.walk lives only in the sqlite file, which the .check format cannot query):
sqlite3 -readonly <db> "select json_extract(payload,'$.fly_spline')>0, count(*), count(distinct guid), round(max(json_extract(payload,'$.max_above')),3), sum(json_extract(payload,'$.max_above')>0.2) from event where run_id=2 and feature='surface' and type='walk' group by 1"
-> fly_spline>0: 32 windows, 3 bots, max_above 0.073, 0 over 0.2 (mount 130092 Red Flying Cloud, map 2444)
-> fly_spline=0: 2073 windows, 4 bots, max_above 0.0, 0 over 0.2
Baseline (slice-i1065 run 6, build 669bb6a7fa95): fly_spline>0 windows 13 of 96 over 0.2, max 1.14.
No Travel.flight.leg row in this run.
