"""Per Nek'zali pull: melee OUT_OF_RANGE refusals on Nek'zali (at the reached spot / walking, oor-classify's labels),
range-gate skips on Nek'zali, melee active time per spec, gap-closer casts per minute. args: events.sqlite encounter_id..."""
import bisect, json, sqlite3, statistics, sys
db = sqlite3.connect(sys.argv[1])
GAP = {100: 'Charge', 6544: 'Heroic Leap', 190784: 'Divine Steed', 48265: "Death's Advance"}
for eid in map(int, sys.argv[2:]):
    t0, t1, result = db.execute("select opened_ms, ended_ms, result from encounter where id=?", (eid,)).fetchone()
    mins = (t1 - t0) / 60000
    melee = {g for g, p in db.execute("select guid, payload from event where feature='encounter' and type='stand_sample' and t between ? and ?", (t0, t1)) if json.loads(p).get('role') in ('melee', 'tank')}
    ctx = {}
    for g, t, ty, p in db.execute("select guid, t, type, payload from event where feature='encounter' and type in ('stand','move','walk_out','carried','soak','stand_sample') and t between ? and ? order by t", (t0 - 5000, t1)):
        ctx.setdefault(g, []).append((t, ty, json.loads(p)))
    def label(g, t):
        evs = ctx.get(g, []); j = bisect.bisect_right([e[0] for e in evs], t) - 1
        while j >= 0 and evs[j][1] == 'stand_sample':
            j -= 1
        if j < 0 or t - evs[j][0] > 3000:
            return 'other'
        ty, pl = evs[j][1], evs[j][2]
        if ty == 'stand':
            return 'at_spot' if pl.get('kind') == 'melee' and pl.get('spot_yd', 0) <= 3 else 'other'
        if ty == 'move':
            return 'walking' if pl.get('dest_yd', 0) > 3 else 'other'
        return 'other'
    ref = {'at_spot': 0, 'walking': 0, 'other': 0}
    for g, t, p in db.execute("select guid, t, payload from event where feature='rotation' and type='cast_refused' and t between ? and ?", (t0, t1)):
        d = json.loads(p)
        if g in melee and d.get('result') == 'SPELL_FAILED_OUT_OF_RANGE' and str(d.get('target', '')).startswith("Nek'zali"):
            ref[label(g, t)] += 1
    skip = {'at_spot': 0, 'walking': 0, 'other': 0}
    for g, t, p in db.execute("select guid, t, payload from event where feature='rotation' and type='cast' and t between ? and ? and payload like '%out_of_range%'", (t0, t1)):
        d = json.loads(p)
        if g in melee and d.get('gate') == 'out_of_range' and str(d.get('target', '')).startswith("Nek'zali"):
            skip[label(g, t)] += 1
    print(f"== encounter {eid} {result} {(t1 - t0) / 1000:.1f} s")
    print(f"  melee OUT_OF_RANGE refusals on Nek'zali: total {sum(ref.values())}, at the reached spot {ref['at_spot']}, walking {ref['walking']}, other {ref['other']}")
    print(f"  melee range-gate skips on Nek'zali (5 s buckets per spell): total {sum(skip.values())}, at spot {skip['at_spot']}, walking {skip['walking']}, other {skip['other']}")
    spec = {}
    for name, cls, sp, role, present, active in db.execute("select name, class, spec, role, present_ms, active_ms from encounter_player where encounter=?", (eid,)):
        if role in ('dps', 'tank') and sp in (70, 71, 72, 73, 251, 104, 577, 581, 66, 250, 252, 103, 255, 259, 260, 261, 263, 268, 269):
            spec.setdefault(sp, []).append(100.0 * active / present if present else 0)
    print("  melee active % per spec:", {s: [round(v, 1) for v in vs] for s, vs in sorted(spec.items())})
    names = dict(db.execute("select guid, name from encounter_player where encounter=?", (eid,)))
    specs = dict(db.execute("select guid, spec from encounter_player where encounter=?", (eid,)))
    rows = {}
    for g, s, n in db.execute("select guid, spell, hits from encounter_spell where encounter=? and kind='cast' and spell in (%s)" % ','.join(map(str, GAP)), (eid,)):
        rows.setdefault((GAP[s], specs.get(g)), []).append(round(n / mins, 2))
    print("  gap-closer casts per minute (ability, spec): ", {f"{a} {sp}": v for (a, sp), v in sorted(rows.items(), key=str)})
