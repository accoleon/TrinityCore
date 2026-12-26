"""Damage and casts of the logs and of our keys as one list per side; seconds sorted by the number of creatures the party strikes."""
import importlib.machinery, sys, sqlite3, types, pickle, os, collections as C
sys.dont_write_bytecode = True
for p in ('lib', 'mplus-compare', 'mplus-run'): sys.path.insert(0, '/home/accoleon/wowmidnight/tools/' + p)
_L = importlib.machinery.SourceFileLoader('mc', '/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
mc = types.ModuleType('mc'); mc.__file__ = _L.path; sys.modules['mc'] = mc
exec(compile(open(_L.path).read(), _L.path, 'exec'), mc.__dict__)
T = os.environ.get('SH_TMP', '/tmp/i1903tu/sh'); os.makedirs(T + '/ref', exist_ok=True)
R = {'blood': '22980036', 'blood24': 'nMqTCFLx9XH31vG6#14'}
ROUTES = ('log-23320902', 'log-24460440', 'log-24953478')
SPELLS = mc.Spells()
W = 620
BINS = [(1, 1), (2, 3), (4, 6), (7, 10), (11, 99)]
def b(n): return next((i for i, (a, c) in enumerate(BINS) if a <= n <= c), None)

def ref(route):
    r = R.get(route, route.replace('log-', ''))
    return mc.resolve_ref(r, mc.WclCache(mc.runtime_root() / 'cache' / 'warcraftlogs'))

class Side: pass

def load_ref(route):
    f = f'{T}/ref/{route}.pkl'
    if os.path.exists(f): return pickle.load(open(f, 'rb'))
    r = ref(route); pl = r.players(); s = Side(); s.route = route; s.name = 'log'
    spec = {a: p['spec'] for a, p in pl.items()}; ac, names = r.master()
    s.names = names
    s.dmg = sorted((t, spec[a], sp, am, tg, pet, cr) for a, l in mc.ref_player_damage(r, -5, 2000).items() for t, sp, am, pet, cr, tg in l)
    s.casts = sorted((t, spec[a], sp, f'{tg}.{e.get("targetInstance", 0)}' if tg else '') for a, l in mc.ref_player_casts(r, -5, 2000).items() for t, sp, tg, e in l)
    s.dead = []
    for e in r.events('Deaths', 'Friendlies', check=False):
        if e.get('targetID') in pl: s.dead.append((r.fs(e['timestamp']), r.fs(e['timestamp']) + 60, spec[e['targetID']]))
    s.entry = lambda k: None
    s.ent = {k: ac.get(int(k.split('.')[0]), {}).get('gameID') for k in {d[4] for d in s.dmg}}
    s.entry = None
    pickle.dump(s, open(f, 'wb')); return s

def load_ours(db, route=None, sources=("rotation", "heal", "cooldown", "kick", "item", "chain", "lust")):
    st = os.stat(db); f = f'{T}/ref/{os.path.basename(db)}-{st.st_size}.pkl'
    if os.path.exists(f): out = pickle.load(open(f, 'rb'))
    else:
        o = mc.Ours(db) if False else None
        d = sqlite3.connect(f'file:{db}?mode=ro', uri=True); out = []
        rn = d.execute('select max(run_id) from keystone_run').fetchone()[0]
        O = OursDb(d)
        for k, inst, st0, lv, rt, party in d.execute('select id,instance_id,started_ms,level,route,party from keystone_run where run_id=?', (rn,)).fetchall():
            s = Side(); s.route = rt; mem = {g: (sp, n) for g, sp, n in d.execute('select guid,spec,name from keystone_member where keystone_run=?', (k,))}
            s.name = list(mem.values())[0][1][-2:]; s.mem = mem; s.inst = inst; s.st = st0; s.run = rn; s.level = lv
            spec = {g: mc.SPEC_NAMES.get(m[0]) for g, m in mem.items()}
            ent = dict(d.execute('select id,entry from unit')); lo, hi = st0 - 5000, st0 + 2000000
            s.ent = {}
            s.dmg = []
            for t, g, sp, tg, a, src, fl in d.execute('select t,guid,spell,target,amount,source,flags from damage_done where run_id=? and instance_id=? and t between ? and ?', (rn, inst, lo, hi)):
                if g in mem and ent.get(tg): s.dmg.append(((t - st0) / 1000, spec[g], sp or 0, a or 0, tg, ent.get(src, 0) if src else 0, bool((fl or 0) & 2))); s.ent[tg] = ent[tg]
            s.dmg.sort(); s.casts = []
            P = types.SimpleNamespace(db=O, run=rn, members={g: dict(spec_id=m[0]) for g, m in mem.items()}, chain=[])
            P.chain = O.rows(list(mem), 'chain', None, lo, hi, rn)
            for g in mem:
                for t, sp, src, p in mc.landed_casts(P, g, lo, hi, sources):
                    s.casts.append(((t - st0) / 1000, spec[g], sp, (p.get('target_guid') or p.get('target') or '', src)))
            s.casts.sort(key=lambda x: x[:3]); s.dead = []
            for g in mem:
                run = None
                for t, hp in d.execute('select t,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t', (rn, g, lo, hi)):
                    if hp == 0 and run is None: run = t
                    if hp and run is not None: s.dead.append(((run - st0) / 1000 - 1, (t - st0) / 1000 + 1, spec[g])); run = None
                if run is not None: s.dead.append(((run - st0) / 1000 - 1, 2000, spec[g]))
            out.append(s)
        pickle.dump(out, open(f, 'wb'))
    return [s for s in out if route in (None, s.route)]

class OursDb:
    sampled = True
    def __init__(self, d): self.d = d
    def q(self, sql, *a): return self.d.execute(sql, a).fetchall()
    def rows(self, guids, feature, types_, lo, hi, run):
        import json
        if isinstance(types_, str): types_ = (types_,)
        sql = f"select t,guid,payload,type from event_row where run_id=? and guid in ({','.join(map(str, guids))}) and feature=? and t between ? and ?"
        a = [run, feature, lo, hi]
        if types_: sql += f" and type in ({','.join('?' * len(types_))})"; a += types_
        out = []
        for t, g, p, ty in self.d.execute(sql + ' order by t', a):
            d = json.loads(p); d.setdefault('type', ty); out.append((t, g, d))
        return out

def struck(s, lo=0, hi=W):
    """second -> bin of the creatures struck within a second of it; seconds with a member dead are left out."""
    tg = C.defaultdict(set)
    for d in s.dmg:
        if lo - 1 <= d[0] < hi + 1: tg[int(d[0])].add(d[4])
    dead = {x for a, z, _ in s.dead for x in range(max(0, int(a)), min(hi, int(z) + 1))}
    return {x: b(len(tg[x] | tg.get(x - 1, set()) | tg.get(x + 1, set()))) for x in range(lo, hi) if x in tg and x not in dead}
