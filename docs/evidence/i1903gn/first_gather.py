"""The first gather at +24 with the Spirit of Hunger in it from the start: the clock starts at the first second in which the dealers hit six
creatures, the Spirit stands there at once and its Effigies come as much earlier as it does. Damage only: whether the members survive the
extra Spirit is not modelled. Before its recorded arrival the Spirit takes its own recorded area damage over the median creature's, times
AREA (one more creature in an area raises its damage with the exponent of aoe_exp.txt); afterwards the recorded one. first_gather.py stands.pkl incoming-seeds.txt ours.pkl"""
import pickle, sys, copy, collections as C, statistics as st
import replay
AREA = .64
K = {k['name']: k for k in pickle.load(open(sys.argv[3], 'rb')).values()}
rows = C.defaultdict(list)
for s in replay.S:
    if s['level'] != 24 or s['start'] > 100: continue
    hit = C.defaultdict(set)
    for t, g, d in K[s['party']]['rows']['damage.done']:
        if d['target_entry']: hit[int(t)].add(d['target_guid'])
    t0 = min(t for t in hit if t > 5 and len(hit[t]) >= 6); shift = max(0, int(s['start'] - t0)); n = s['n']
    # the same stand on the gather's clock
    late = copy.deepcopy(s); late['n'] = n + shift
    before = C.defaultdict(lambda: [0] * shift)
    for t, g, d in K[s['party']]['rows']['damage.done']:
        x = int(t - t0)
        if 0 <= x < shift and d['target_guid'] in late['creatures']: before[d['target_guid']][x] += d['amount']
    for z, c in late['creatures'].items():
        c['a'] += shift; c['dead'] = c['dead'] and c['dead'] + shift
        c['before'] = max(0, c['before'] - sum(before[z])); c['area'] = before[z] + c['area']; c['by'] = {d: [0] * shift + v for d, v in c['by'].items()}
    early = copy.deepcopy(late); sp = early['spirit']
    med = [st.median(v) if (v := [c['area'][x] for z, c in early['creatures'].items() if z != sp and c['e'] != 245567 and c['area'][x] > 0]) else 0 for x in range(early['n'])]
    own = early['creatures'][sp]['area']; seen = [x for x in range(shift, early['n']) if med[x] and own[x]]
    level = sum(own[x] for x in seen) / sum(med[x] for x in seen)          # the Spirit's recorded area damage over the median creature's
    for z, c in early['creatures'].items():
        if z == sp: c['a'] = 0; c['area'] = [AREA * level * med[x] for x in range(shift)] + c['area'][shift:]
        elif c['e'] == 245567:
            c['a'] = max(0, c['a'] - shift); c['dead'] = c['dead'] and max(0, c['dead'] - shift); c['area'] = c['area'][shift:] + [0] * shift
    for name, stand, rule in (('recorded', late, 'recorded'), ('one priority enemy', late, 'shared'), ('one priority enemy, Spirit from the start', early, 'shared')):
        r = replay.run(stand, rule); rows[name].append((s['party'], shift, r['spirit'], r['end'], r['casts'], r['second'], r['feast'], r['total']))
for name, v in rows.items():
    print(name)
    for r in v: print('   %s Spirit joins %2d s after the gather is hit; Spirit dead at %3d s, last creature at %3d s, Effigy casts %d (second %d), damage %.0fM' % (r[:6] + (r[7],)))
    print('   median: Spirit dead %.1f s, last creature %.1f s; mean damage %.0fM' % (st.median(r[2] for r in v), st.median(r[3] for r in v), st.mean(r[7] for r in v)))
