"""How long Healing Spheres lie: casts 124503/124506 (a sphere each) against heals 124507 (taken) and 178173 (ran out), per ranked run."""
import json, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1]))
A = C.Counter(); allage = []; delay = []; TO = C.Counter(); expire = []; eh = []; first = C.Counter()
for r in o:
    e = r['ev']; sp = [(x['timestamp'], 0, 's', x['abilityGameID']) for x in e['casts'] if x['abilityGameID'] in (124503, 124506)]
    he = [(x['timestamp'], 1, 'h', x['abilityGameID']) for x in e['heal'] if x['abilityGameID'] in (124507, 178173)]
    ex = [x['timestamp'] for x in e['casts'] if x['abilityGameID'] == 322101]
    q = []; open_ = C.Counter(); under = 0; near = C.Counter(); ns = 0; prev = None
    ages = []; atspawn = []; ts = sorted(sp + he)
    ht = sorted(x[0] for x in he)
    import bisect
    for i, (t, _, k, a) in enumerate(ts):
        if k == 's':
            ns += 1; atspawn.append(len(q)); q.append(t)
            j = bisect.bisect_left(ht, t - 5); near[j < len(ht) and ht[j] - t <= 50] += 1
        else:
            if any(0 <= t - x <= 400 for x in ex): eh.append(1)
            if q:
                g = q.pop(0); (expire if a == 178173 else ages).append((t - g) / 1000)
            else: under += 1
    allage += ages
    pair = sum(1 for a, b in zip(sorted(sp), sorted(sp)[1:]) if b[0] - a[0] <= 20)
    c = C.Counter(atspawn)
    print(r['name'], r['key'], 'spheres', ns, 'taken', len(ages), 'ran out', sum(1 for x in he if x[3] == 178173), 'heals without a sphere', under,
          'spawned within 20 ms of another', pair, 'lying as one spawns', dict(sorted(c.items())), 'a heal within 50 ms of the spawn', near[True], 'median age s', round(st.median(ages), 1))
q = lambda v: [round(x, 1) for x in st.quantiles(v, n=10)]
print('age when taken, deciles', q(allage)); print('age when 178173 heals, deciles', q(expire)); print('heals within 0.4 s of Expel Harm', len(eh))
