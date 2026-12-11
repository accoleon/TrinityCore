"""Per pull: melee OUT_OF_RANGE refusals by target, stand distances, well hits. args: events.sqlite"""
import json, sqlite3, statistics, sys
db = sqlite3.connect(sys.argv[1])
encs = db.execute("select id, opened_ms, ended_ms, result from encounter where encounter_id=3470 order by id").fetchall()
names = dict(db.execute("select guid, name from bot"))
for eid, t0, t1, result in encs:
    print(f"== encounter {eid} {result} {(t1 - t0) / 1000:.1f} s")
    melee = set()
    for guid, p in db.execute("select guid, payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1)):
        if json.loads(p).get('role') in ('melee', 'tank'):
            melee.add(guid)
    oor = {}
    for guid, p in db.execute("select guid, payload from event where type='cast_refused' and t between ? and ?", (t0, t1)):
        d = json.loads(p)
        if d.get('result') != 'SPELL_FAILED_OUT_OF_RANGE' or guid not in melee:
            continue
        oor.setdefault(names.get(guid, guid), {}).setdefault(d.get('target'), 0)
        oor[names.get(guid, guid)][d.get('target')] += 1
    tot = {}
    for n, m in oor.items():
        for tgt, c in m.items():
            tot[tgt] = tot.get(tgt, 0) + c
    print("  melee OUT_OF_RANGE by target:", tot)
    print("  per bot (Nek'zali):", {n: m.get("Nek'zali the Soulcoiler", 0) for n, m in sorted(oor.items())})
    # stand events: spot distances from the well centre and target
    kinds = {}
    for p, in db.execute("select payload from event where feature='encounter' and type='stand' and t between ? and ?", (t0, t1)):
        d = json.loads(p)
        k = (d.get('kind'), d.get('target'))
        if d.get('kind') not in ('melee', 'reach', 'rim'):
            continue
        kinds.setdefault(k, []).append(d)
    for (k, tgt), ds in sorted(kinds.items(), key=lambda kv: str(kv[0])):
        sn = [d['spot_no_go_yd'] for d in ds]
        st = [d.get('spot_target_yd') for d in ds if d.get('spot_target_yd') is not None]
        ir = sum(1 for d in ds if d.get('in_reach'))
        mr = sorted({round(d.get('melee_range', 0), 1) for d in ds})
        print(f"  stand {k:5s} {tgt:26s} n={len(ds):3d} spot_from_centre min/med/max {min(sn):.1f}/{statistics.median(sn):.1f}/{max(sn):.1f}"
              + (f" spot_from_target med/max {statistics.median(st):.1f}/{max(st):.1f}" if st else "") + f" in_reach {ir}/{len(ds)} melee_range {mr}")
    # sampled melee positions: distance to the well centre and to the boss
    samples = [json.loads(p) for g, p in db.execute("select guid, payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1)) if json.loads(p).get('role') == 'melee']
    onb = [s for s in samples if s.get('on_boss')]
    if onb:
        ng = [s['no_go_yd'] for s in onb]
        by = [s['boss_yd'] for s in onb]
        print(f"  melee samples on Nek'zali: n={len(onb)} centre_yd min/med {min(ng):.1f}/{statistics.median(ng):.1f}; boss_yd med/max {statistics.median(by):.1f}/{max(by):.1f}; in reach {sum(1 for s in onb if s.get('boss_in_reach'))}/{len(onb)}; under 9.5 yd from centre {sum(1 for s in onb if s['no_go_yd'] < 9.5)}")
    # Soulcoil Well ticks (1290390) taken by melee bots
    wt = {}
    for guid, p in db.execute("select guid, payload from event where feature='damage' and type='taken' and t between ? and ?", (t0, t1)):
        d = json.loads(p)
        if d.get('spell') == 1290390 and guid in melee:
            wt[names.get(guid, guid)] = wt.get(names.get(guid, guid), 0) + 1
    print("  Soulcoil Well ticks taken by melee:", wt or 0)
