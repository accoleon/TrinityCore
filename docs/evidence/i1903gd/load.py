"""load.py: one record per party (ours) or stored run (reference), the healer seen from the key start -> /tmp/gd/sides.pkl
rec: side, label, end, dmg [(s, spell, amount, target, entry, pet, crit)] of the healer, casts [(s, spell)], pdmg {spec: [(s, amount, target, entry)]},
hp {member: [(s, frac)]}, role {member: t/h/d}, dead [(s, member)] , boss [(name, lo, hi)], pos [(s, x, y)] of the healer, holds [(begin, end, spell, landed)]"""
import sys, os, json, collections, pickle
from pathlib import Path
EV = Path(os.environ.get('GD_EV', os.path.dirname(os.path.dirname(os.path.abspath(__file__))))); sys.path.insert(0, str(EV / 'i1903eu'))
import pack_lib as L
from concurrent.futures import ProcessPoolExecutor
mpc = L.mpc
ARCH = {'dj': 'i1903dj/bots-events-final-w5.sqlite.zst:8,9', 'dn': 'i1903dn/bots-events-final.sqlite.zst:3', 'dm': 'i1903dm/bots-events-final.sqlite.zst:2'}
ARCH.update(x.split('=') for x in os.environ.get('GD_ARCH', '').split(',,') if x)   # GD_ARCH='nw=<set>/<archive>.sqlite.zst:<runs>': one more recording under $RUNTIME_ROOT/evidence, shown as 'ours nw'
if os.environ.get('GD_ONLY'): ARCH = {k: v for k, v in ARCH.items() if k == os.environ['GD_ONLY']}
REFS = {'26582959': '+24', '27596246': '+25', '27700909': '+22', '24884139': '+19', '26135323': '+18', '27351116': '+17'}
MORE = {'7gZwzt2h9YMVcFTQ#4': '+25b', '2hWPTdbq1fjvVR6H#24': '+25c'}   # fetch.py puts them in the response cache
BOSS = {241812: 'The Hoardmonger', 244100: 'Sentinel of Winter', 243030: 'Nalorakk'}


def ref(i, lab):
    r = mpc.resolve_ref(i, mpc.WclCache(L.RT / 'cache' / 'warcraftlogs')); pl = r.players(); ow = r.owner(); act, _ = r.master()
    h = [a for a in pl if pl[a]['spec'] == 'Shaman-Restoration'][0]; role = {a: pl[a]['role'][0] for a in pl}
    D = mpc.ref_player_damage(r, 0, None); ent = lambda k: act.get(int(k.split('.')[0]), {}).get('gameID', 0)
    rec = dict(side='ref', label=lab, id=i, h=h, role=role)
    rec['dmg'] = [(x[0], x[1], x[2], x[5], ent(x[5]), x[3], x[4]) for x in D[h]]
    rec['pdmg'] = {pl[a]['spec']: [(x[0], x[2], x[5], ent(x[5])) for x in v] for a, v in D.items()}
    rec['casts'] = [(c[0], c[1]) for c in mpc.ref_player_casts(r, 0, None, 100).get(h, [])]
    hold = []; beg = None
    for e in r.events('Casts', 'Friendlies'):
        if e.get('sourceID') != h: continue
        t = r.fs(e['timestamp']); s = e['abilityGameID']
        if e['type'] == 'begincast':
            if beg: hold.append((beg[0], t, beg[1], 0))
            beg = (t, s)
        elif e['type'] == 'cast' and beg and beg[1] == s and t - beg[0] < 4: hold.append((beg[0], t, s, 1)); beg = None
    rec['holds'] = hold
    P = r.positions(); rec['hp'] = {a: [(x[0], x[4] / x[5]) for x in P.get(f'{a}.0', []) if x[5]] for a in pl}; rec['pos'] = [(x[0], x[1], x[2]) for x in P.get(f'{h}.0', [])]
    if r.record: rec['boss'] = [(p.get('name') or p.get('boss') or str(p['wow_encounter_id']), p['fight_start_s'], p['fight_end_s']) for p in r.record['pulls'] if p.get('wow_encounter_id')]
    else: rec['boss'] = next([(p['name'], r.fs(p['startTime']), r.fs(p['endTime'])) for p in f['dungeonPulls'] if p['encounterID']] for n, q in r.pages.items() if 'dungeonPulls' in q for f in r.cache.page(n)['data']['reportData']['report']['fights'] if f.get('dungeonPulls') and f['id'] == r.fight)
    rec['dead'] = []
    try:
        for e in r.events('Deaths', 'Friendlies'):
            if e.get('targetID') in pl: rec['dead'].append((r.fs(e['timestamp']), e['targetID']))
    except Exception: pass
    rec['end'] = max(x[0] for v in D.values() for x in v); return [rec]


def ours(k):
    o = mpc.Ours(str(L.RT / 'evidence' / ARCH[k])); out = []
    for P in o.parties(24, None):
        hh = [g for g, m in P.members.items() if m['spec'] == 'Shaman-Restoration']
        if not hh or len(P.members) != 5: continue
        h = hh[0]; hi = P.wipes[0] if P.wipes else P.last; S = lambda t: (t - P.start) / 1000
        rec = dict(side='ours', label=f'{k} {P.label.split()[-1]}', h=P.members[h]['name'], role={m['name']: m['role'][0] for m in P.members.values()}, end=S(hi), wiped=bool(P.wipes))
        rec['dmg'] = []; rec['pdmg'] = {}; rec['hp'] = collections.defaultdict(list); hb = []
        for g, m in P.members.items():
            v = []
            for t, _, d in o.rows([g], 'damage', 'done', P.start, hi, P.run):
                if not d.get('target_entry'): continue
                v.append((S(t), d.get('amount') or 0, d.get('target_guid', ''), d['target_entry']))
                if g == h: rec['dmg'].append((S(t), d.get('spell') or 0, d.get('amount') or 0, d.get('target_guid', ''), d['target_entry'], d.get('source_entry') or 0, bool(d.get('crit'))))
                if d['target_entry'] == 241812: hb.append(S(t))
            rec['pdmg'][m['spec']] = v
            for t, _, d in o.rows([g], 'damage', 'taken', P.start, hi, P.run):
                if d.get('max_hp'): rec['hp'][m['name']].append((S(t), d['hp'] / d['max_hp']))
            for t, _, d in o.rows([g], 'heal', 'done', P.start, hi, P.run):
                if d.get('target') in rec['role'] and d.get('target_max_hp'): rec['hp'][d['target']].append((S(t), d['target_hp'] / d['target_max_hp']))
        rec['hp'] = {n: sorted(v) for n, v in rec['hp'].items()}
        rec['casts'] = [(S(c[0] - (c[3].get('read_ms') or 0)), c[1]) for c in mpc.dedupe_casts(mpc.our_casts(P, h, P.start, hi, mpc.ALL_SOURCES))]
        C = []; W = collections.Counter()
        for t, _, d in o.rows([h], 'rotation', ('cast',), P.start, hi, P.run):
            if d.get('what') == 'face_hold': C.append([S(t), S(t) + d.get('cast_ms', 0) / 1000, d['spell'], 0])
            elif d.get('what') == 'face_hold_end' and C and C[-1][2] == d['spell']: C[-1][1] = S(t); C[-1][3] = int(d['outcome'] == 'landed')
        rec['holds'] = [tuple(c) for c in C]
        rec['pos'] = [(S(t), x, y) for t, x, y in o.con.execute('select t,x,y from event where guid=? and run_id=? and t between ? and ? and x is not null order by t', (h, P.run, P.start, hi))]
        rec['boss'] = [('The Hoardmonger', min(hb), S(hi))] if hb else []
        rec['dead'] = sorted((S(t), P.members[g]['name']) for g, v in P.deaths.items() for t in v if t <= hi + 1500)
        if rec['dmg']: out.append(rec)
    return out


if __name__ == '__main__':
    R = []
    with ProcessPoolExecutor(6) as ex:
        F = [ex.submit(ref, i, l) for i, l in dict(REFS, **MORE).items()] + [ex.submit(ours, k) for k in ARCH]
        for f in F:
            try: R += f.result()
            except Exception as e: print('skipped', repr(e)[:300])
    for r in R: print(r['side'], r['label'], round(r['end']), len(r['dmg']), len(r['casts']), len(r['holds']), [(b[0], round(b[1]), round(b[2])) for b in r['boss']], len(r['dead']), {m: len(v) for m, v in r['hp'].items()})
    pickle.dump(R, open(os.environ.get('GD_TMP', '/tmp/gd') + '/sides.pkl', 'wb'))
