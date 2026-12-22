"""load.py OUT.pkl TAG=DB:RUN[,RUN..] .. - per party and run at +24 the events of the melee readers, seconds from the run's first event.
done: t member guid entry spell amount kind killed x y | taken: t member guid entry spell kind outcome removed absorbed hp max killed x y original | heal: t healer target effective
cast: t member spell target_name target_entry | died: t member | hold: t member what target entry mine hers share ceiling enemies holder | target: t member what name entry reason
eng: t entry guid victim | kill: t guid entry | stand: t result x y | wipe"""
import collections as C, json, pickle, sqlite3, sys
sys.path.insert(0, sys.path[0]); import names as N
def load(db, runs, tag, key=24):
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); out = []
    for run in runs:
        nm = N.of(c, run); lev = {}
        for g, p in c.execute("select guid,payload from event where run_id=? and feature='pull' and type='capacity'", (run,)):
            k = json.loads(p).get('key_level')
            if k and g in nm: lev[nm[g][-2:]] = k
        P = {s: C.defaultdict(list) for s, k in lev.items() if k == key}; grp = {}; t0 = None
        q = c.execute("""select t,guid,feature,type,payload,x,y from event where run_id=? and ((feature='damage' and type in ('taken','done')) or (feature='heal' and type='done') or (feature='rotation' and type in ('cast_verified','cast_unverified'))
          or (feature='death' and type='died') or feature='wipe' or (feature='target' and type in ('threat_hold','assist','decision','attack')) or (feature='cooldown' and type='cast') or (feature='pull' and type in ('engaged','kill','stand','leftover'))) order by t,id""", (run,))
        for t, g, f, y, p, x, z in q:
            t0 = t0 or t; s = (t - t0) / 1000; n = nm.get(g, ''); r = P.get(n[-2:])
            if r is None: continue
            d = json.loads(p)
            if y == 'done' and f == 'damage': r['done'].append((s, n, d['target_guid'], d['target_entry'], d['spell'], d['amount'], d['kind'], d['killed'], x, z, d.get('source_entry', 0)))
            elif y == 'taken': r['taken'].append((s, n, d.get('source_guid') or '', d.get('source_entry'), d.get('spell'), d['kind'], d['outcome'], d['health_removed'], d['absorbed'], d['hp'], d['max_hp'], d['killed'], x, z, d['original']))
            elif f == 'heal': r['heal'].append((s, n, d['target'], d['spell'], d['effective']))
            elif f in ('rotation', 'cooldown'): r['cast'].append((s, n, int(d.get('spell') or 0), d.get('target', ''), d.get('target_entry', 0), y))
            elif f == 'death': r['died'].append((s, n, d))
            elif y == 'threat_hold': r['hold'].append((s, n, d))
            elif f == 'target': r['target'].append((s, n, y, d))
            elif f == 'wipe': r['wipe'].append((s, n, y, d))
            else: r[y].append((s, n, d))
        cl = {nm[g]: k for g, k in c.execute('select guid,class from bot') if g in nm}
        for k, r in P.items(): out.append(dict(tag=tag, run=run, party=k, ev=dict(r), cls={n: x for n, x in cl.items() if n[-2:] == k})); print(tag, run, k, {x: len(v) for x, v in r.items()}, flush=True)
    return out
if __name__ == '__main__':
    o = []
    for a in sys.argv[2:]: tag, x = a.split('='); db, runs = x.rsplit(':', 1); o += load(db, [int(r) for r in runs.split(',')], tag)
    pickle.dump(o, open(sys.argv[1], 'wb'))
