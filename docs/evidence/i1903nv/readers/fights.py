"""fights.py: every closed capacity decision of the archives, and the gathers of the log, as one fight in WORK/f_<set>.pkl.
Second 0: the first creature of the gather fighting. Arrays hold one value a second: raw (after armor, before absorbs and Stagger) on the tank,
the tank's health lost, its own absorbs, others' absorbs on it, its own heals (all, effective), others' heals on it; the same for the others; the party's damage."""
import collections as C, json, pickle, sqlite3, sys
from concurrent.futures import ProcessPoolExecutor
W = '/home/accoleon/wowmidnight-runtime/evidence/i1903nv/w'
SETS = dict(no=(3,), nb=(3,), mj=(3,), ky=(3, 5))
SPEC = {6: 'Blood', 10: 'Brewmaster', 11: 'Guardian', 2: 'Protection', 12: 'Vengeance', 1: 'ProtectionWarrior'}
KEYS = 't_raw t_lost t_own_abs t_ext_abs t_own_heal t_own_eff t_ext_heal o_raw o_lost o_heal o_own dmg'.split()
SKIP_FREE = '--decided' in sys.argv
def blank(n): return {k: [0.0] * n for k in KEYS}
def one(key):
    c = sqlite3.connect(f'file:{W}/raw/{key[:2]}.sqlite?mode=ro', uri=True); names = {}; cls = {}
    for g, n, k in c.execute('select guid,name,class from bot'): names[n] = g; cls[n] = k
    out = []
    for r in SETS[key]:
        P = C.defaultdict(list); start = {}; boss = [tuple(x) for x in c.execute('select instance_id,opened_ms,coalesce(ended_ms,opened_ms+300000) from encounter where run_id=?', (r,))]
        for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and ((feature='pull' and type='capacity') or (feature='run' and type='keystone')) order by id", (r,)):
            p = json.loads(p); g = p.get('group')
            if p.get('result') == 'running': start.setdefault(g, t)
            elif g: P[g].append((t, p))
        for g, rows in P.items():
            dec = {}
            # fights no decision covers (a pull with one pack is taken unasked, creatures that join): the model of the last decision before them
            cover = []; last = None; seqs = {}
            for t, p in rows:
                if p['result'] == 'decide': seqs[p['seq']] = p
                if p['result'] == 'outcome' and p.get('seq') in seqs: cover.append((t - int(p['fight_s'] * 1000), t))
            someone = next(iter(seqs.values()), None)
            if someone and not SKIP_FREE:
                who = [names.get(m.split(':')[0]) for m in someone['members'].split()]; hit = [x[0] for x in c.execute(f"select t from event where run_id=? and guid in ({','.join(map(str, who))}) and subsystem='Combat' and feature='damage' and type='taken' and payload like '%Creature-%' and t>=? order by t", (r, start.get(g, 0)))]
                hit = [t for t in hit if not any(a - 1000 <= t <= b + 4000 for a, b in cover) and not any(i == someone['instance_id'] and a - 1000 <= t <= b + 4000 for i, a, b in boss)]; span = []
                for t in hit:
                    if span and t - span[-1][1] <= 5000: span[-1][1] = t
                    else: span.append([t, t])
                for k, (a, b) in enumerate(span):
                    before = [p for t, p in rows if p['result'] == 'decide' and t <= b] or [someone]
                    if b - a >= 10000: rows.append((b, dict(result='outcome', seq=-1 - k, fight_s=(b - a) / 1000, outcome='kill', instance_id=someone['instance_id'], free=True))); dec[-1 - k] = dict(before[-1], beside=0, route_pulls='-', patrols='')
            for t, p in rows:
                if p['result'] == 'decide': dec[p['seq']] = p
                if p['result'] != 'outcome' or p.get('seq') not in dec: continue
                d = dec[p['seq']]; t0 = t - int(p['fight_s'] * 1000); n = int(p['fight_s']) + 2
                role = {m.split(':')[0]: m.split(':')[1] for m in d['members'].split()}; tank = next((k for k, v in role.items() if v == 't'), None)
                if tank is None or n > 600: continue
                f = dict(src=key, t1=t, run=r, group=g, seq=p['seq'], level=d['key_level'], spec=SPEC.get(cls.get(tank), str(cls.get(tank))), healer=cls.get(next((k for k, v in role.items() if v == 'h'), ''), 0),
                    classes=[cls.get(k) for k in role], d=d, o=p, at=(t0 - start.get(g, t0)) / 1000, boss=any(i == p['instance_id'] and a < t and b > t0 for i, a, b in boss), life={}, deaths=[], maxhp={}, abs=C.Counter(), hits=C.Counter(), o_hits=C.Counter(), by={ro + str(i): [[0.0] * n, [0.0] * n, 0] for i, ro in enumerate(role.values())}, **blank(n)); slot = {m: ro + str(i) for i, (m, ro) in enumerate(role.items())}
                def seen(u, s, e, amount=0, dead=False):
                    a = f['life'].setdefault(u, [s, s, e, 0, False]); a[0] = min(a[0], s); a[1] = max(a[1], s); a[3] += amount; a[4] |= dead
                for m, ro in role.items():
                    for tt, ty, fe, pl in c.execute("select t,type,feature,payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature in ('damage','heal') and type in ('taken','done')", (names.get(m), t0 - 12000, t + 1500)):
                        s = (tt - t0) / 1000; i = int(s); ok = 0 <= s < n; q = json.loads(pl)
                        if fe == 'heal':
                            x = q.get('target')
                            if x not in role or not ok: continue
                            f['by'][slot[x]][1][i] += q['effective']
                            if x == tank: 
                                if m == tank: f['t_own_heal'][i] += q['amount']; f['t_own_eff'][i] += q['effective']
                                else: f['t_ext_heal'][i] += q['effective']
                            else: f['o_own' if x == m else 'o_heal'][i] += q['effective']
                        elif ty == 'taken':
                            u = q.get('source_guid') or ''; lost = q['health_removed'] + q.get('overkill', 0); f['maxhp'][m] = max(f['maxhp'].get(m, 0), q['max_hp'])
                            creature = u.startswith(('Creature', 'Vehicle')); raw = (lost + q.get('absorbed', 0) + q.get('staggered', 0)) if creature else 0
                            if q.get('killed'): f['deaths'].append((s, ro, q['source_entry'], q['spell'], m))
                            if creature: seen(u, s, q['source_entry'])
                            f['by'][slot[m]][2] = max(f['by'][slot[m]][2], q['max_hp'])
                            if not ok: continue
                            f['by'][slot[m]][0][i] += q['health_removed']
                            if ro == 't':
                                f['t_raw'][i] += raw; f['t_lost'][i] += q['health_removed']; f['hits'][q['source_entry']] += raw
                                for a in (q.get('absorbs') or '').split(','):
                                    if ':' in a: sp, am = a.split(':'); f['abs'][int(sp)] += float(am); f['t_own_abs' if int(sp) in OWN else 't_ext_abs'][i] += float(am)
                            else: f['o_raw'][i] += raw; f['o_hits'][q['source_entry']] += raw; f['o_lost'][i] += q['health_removed']
                        elif (q.get('target_guid') or '').startswith(('Creature', 'Vehicle')):
                            seen(q['target_guid'], s, q['target_entry'], q.get('amount', 0), bool(q.get('killed')))
                            if ok: f['dmg'][i] += q.get('amount', 0)
                # a killing blow that Purgatory or another save answered is no death: the character has to have died
                dead = {m: [x[0] for x in c.execute("select t from event where guid=? and t between ? and ? and feature='death' and type='died'", (names.get(m), t0 - 14000, t + 4000))] for m in role}
                f['deaths'].sort(); f['saved'] = []; hit = set(); real = []
                for x in f['deaths']:
                    near = [(m, d) for m, ds in dead.items() for d in ds if role[m] == x[1] and m == x[4] and -500 <= d - (t0 + x[0] * 1000) <= 2500 and (m, d) not in hit]
                    if near: hit.add(near[0]); real.append(x)
                    else: f['saved'].append(x)
                f['deaths'] = real; out.append(f)
    pickle.dump(out, open(f'{W}/f_{key}.pkl', 'wb')); return key, len(out), C.Counter((f['spec'], f['level'], f['o']['outcome']) for f in out)
# the tank's own absorbs: Blood Shield, Anti-Magic Shell and Zone, Purgatory, Will of the Necropolis, Permafrost, Umbilicus Eternus, Celestial Infusion, trinkets and enchants on itself
OWN = {77535, 48707, 145629, 51052, 114556, 206967, 207203, 391527, 1307578, 322507, 1241059, 1300642, 455179, 414143, 325092, 219809, 410358}
if __name__ == '__main__':
    with ProcessPoolExecutor(4) as ex:
        for x in ex.map(one, sys.argv[1:] or SETS): print(*x, flush=True)
