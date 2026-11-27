import sqlite3, json, sys, collections
BOSSES = {241812, 244100, 246404}
TANKS = "Mwtanka Mwtankb Mwtankc Mwtankd Mwtanke Mwtankf Mwtankg Mwtankh Mwtanki".split()
HEALS = "Mwheala Mwhealb Mwhealc Mwheald Mwheale Mwhealf Mwhealg Mwhealh Mwheali".split()
MAGES = ["Mwm%s%s" % (a, b) for a in "abc" for b in "abcdefghi"]
PARTIES = [[TANKS[k], HEALS[k]] + MAGES[3*k:3*k+3] for k in range(9)]
CONDS = [("count>=3 at 80", 80, 3), ("count>=2 at 80", 80, 2), ("count>=3 at 90", 90, 3), ("count>=2 at 85", 85, 2)]
out = collections.defaultdict(lambda: collections.defaultdict(float))
seen_f = {}
hit_f = {}
for path in sys.argv[1:]:
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    name_of = {}
    rows = db.execute("SELECT t, guid, feature, type, map, payload FROM event WHERE subsystem IN ('Combat','Debug') AND feature IN ('heal','damage','rotation','test') AND type IN ('done','taken','engage','fight_end','hurt') ORDER BY t").fetchall()
    for t, g, f, ty, m, p in rows:
        if f == 'heal':
            d = json.loads(p); name_of[int(d['target_guid'].split('-')[-1], 16)] = d['target']
    hurts = sorted(t for t, g, f, ty, m, p in rows if f == 'test')
    def staged(t):
        return any(h <= t <= h + 40000 for h in hurts)
    hp = {}           # name -> pct
    fight = {}        # healer name -> (start, boss)
    seconds = collections.defaultdict(list)  # (party, kind) -> list of per-second condition tuples
    last_sample = {}
    def sample(k, now):
        h = HEALS[k]
        if h not in fight: return
        start, boss = fight[h]
        prev = last_sample.get(k, now)
        while prev + 1000 <= now:
            prev += 1000
            if staged(prev):
                continue
            vals = [hp.get(n, 100.0) for n in PARTIES[k]]
            kind = 'boss' if boss else 'trash'
            fid = (path, k, start)
            out[kind]['_fights'] = out[kind].get('_fights', 0)
            seen_f.setdefault(kind, set()).add(fid)
            out[kind]['in-combat s'] += 1
            for label, th, c in CONDS:
                if sum(1 for v in vals if v <= th) >= c:
                    out[kind][label] += 1
                    hit_f.setdefault((kind, label), set()).add(fid)
        last_sample[k] = prev
    for t, g, f, ty, m, p in rows:
        if m != 2825: continue
        d = json.loads(p)
        if f == 'heal' and ty == 'done':
            hp[d['target']] = d['target_hp_pct']
        elif f == 'damage' and ty == 'taken' and g in name_of and d.get('max_hp'):
            hp[name_of[g]] = 100.0 * d['hp'] / d['max_hp']
        elif f == 'rotation' and g in name_of and name_of[g] in HEALS:
            h = name_of[g]; k = HEALS.index(h)
            if ty == 'engage':
                if h not in fight:
                    fight[h] = (t, d.get('entry') in BOSSES); last_sample[k] = t
                elif d.get('entry') in BOSSES:
                    fight[h] = (fight[h][0], True)
            elif ty == 'fight_end' and h in fight:
                sample(k, t); del fight[h]
        for k in range(9): sample(k, t)
for kind in ('boss', 'trash'):
    tot = out[kind]['in-combat s']
    print(f"{kind}: {tot:.0f} in-combat healer-seconds, {len(seen_f.get(kind, ()))} fights (healer engage..fight_end), staged hurt +40 s excluded")
    for label, _, _ in CONDS:
        v = out[kind][label]; print(f"  {label:16s} {v:6.0f} s  ({100*v/tot if tot else 0:.1f}%)  per party {v/9:.0f} s, fights reached {len(hit_f.get((kind,label),()))}")
