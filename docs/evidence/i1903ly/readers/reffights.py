"""reffights.py: the gathers of the logs CODE#FIGHT ... in fights.py's form, WORK/f_ref.pkl. A gather: first contacts no more than GAP s apart; its fight runs to the last death of its creatures.
What an earlier gather left alive is in `beside`: (health left, entry)."""
import collections as C, pickle, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parents[1] / 'i1903in/readers'))
from refmat import *
from fights import OWN, W, blank
GAP = 16
def one(sel, end=None):
    r = ref(sel); act, _ = r.master(); pl = r.players(); own = r.owner(); role = {g: {'tank': 't', 'healer': 'h'}.get(i['role'], 'd') for g, i in pl.items()}; tank = next(g for g in pl if role[g] == 't')
    end = end or int(getattr(r, 'seconds', 0) or 1821); fs = lambda e: r.fs(e['timestamp']); gid = lambda a: act.get(a, {}).get('gameID'); n = end + 2; A = blank(n); life = {}; hits = C.Counter(); ohits = []; thits = []; ab = C.Counter(); mx = {}; by = {g: [[0.0] * n, [0.0] * n] for g in pl}
    unit = lambda e, w: (e.get(w + 'ID'), e.get(w + 'Instance') or 0)
    def seen(u, s, amount=0):
        if gid(u[0]) is None or u[0] in pl or u[0] in own: return
        a = life.setdefault(u, [s, s, gid(u[0]), 0, False]); a[0] = min(a[0], s); a[1] = max(a[1], s); a[3] += amount
    for e in r.events('DamageTaken', 'Friendlies', 0, end):
        if e['type'] != 'damage' or e.get('targetID') not in pl: continue
        s = fs(e); i = int(s); m = e['targetID']; lost = e.get('amount', 0); hostile = e.get('sourceID') not in pl and e.get('sourceID') not in own and gid(e.get('sourceID')) is not None
        raw = lost + e.get('absorbed', 0) + e.get('overkill', 0) if hostile else 0; mx[m] = max(mx.get(m, 0), e.get('maxHitPoints', 0))
        if hostile: seen(unit(e, 'source'), s); 
        by[m][0][i] += lost
        if role[m] == 't': A['t_raw'][i] += raw; A['t_lost'][i] += lost; hits[gid(e.get('sourceID'))] += raw; thits.append((s, gid(e.get('sourceID')), raw))
        else:
            if raw: ohits.append((s, gid(e.get('sourceID')), raw))
            A['o_raw'][i] += raw; A['o_lost'][i] += lost
    for e in r.events('Healing', 'Friendlies', 0, end):
        m = e.get('targetID')
        if m not in pl: continue
        i = int(fs(e)); src = own.get(e.get('sourceID'), e.get('sourceID'))
        if e['type'] == 'absorbed' and role[m] == 't': ab[e.get('abilityGameID')] += e.get('amount', 0); A['t_own_abs' if src == m else 't_ext_abs'][i] += e.get('amount', 0)
        if e['type'] == 'heal':
            eff = e.get('amount', 0); by[m][1][i] += eff
            if role[m] == 't':
                if src == m: A['t_own_heal'][i] += eff + e.get('overheal', 0); A['t_own_eff'][i] += eff
                else: A['t_ext_heal'][i] += eff
            else: A['o_own' if src == m else 'o_heal'][i] += eff
    for e in mpc.ref_damage_events(r, 0, end):
        g = e.get('sourceID'); g = g if g in pl else own.get(g)
        if e['type'] == 'damage' and g in pl and e.get('targetID') not in pl and act.get(e.get('targetID'), {}).get('type') != 'Player':
            am = e.get('amount', 0) + e.get('absorbed', 0); seen(unit(e, 'target'), fs(e), am); A['dmg'][int(fs(e))] += am
    dead = {}
    for e in r.events('Deaths', 'Enemies', 0, end):
        if e['type'] == 'death': dead[unit(e, 'target')] = fs(e)
    deaths = sorted((fs(e), role[e['targetID']]) for e in r.events('Deaths', 'Friendlies', 0, end) if e['type'] == 'death' and e.get('targetID') in pl)
    for u, t in dead.items():
        if u in life: life[u][4] = True; life[u][1] = t
    U = sorted((u for u in life if life[u][3] > 1e6), key=lambda u: life[u][0]); groups = []
    for u in U:
        if groups and life[u][0] - life[groups[-1][-1]][0] <= GAP: groups[-1].append(u)
        else: groups.append([u])
    out = []
    for g in groups:
        t0 = life[g[0]][0]; t1 = max(life[u][1] for u in g); a, b = int(t0), min(int(t1) + 1, n)
        left = [(life[u][3], life[u][2], u) for u in U if u not in g and life[u][0] < t0 and life[u][1] > t0 + 1]
        f = dict(src='ref', run=sel, group=sel, seq=len(out) + 1, level=r.level if hasattr(r, 'level') else 24, spec=pl[tank]['spec'].split('-')[-1], at=t0, fight_s=t1 - t0,
            life={u: [life[u][0] - t0, life[u][1] - t0, *life[u][2:]] for u in g}, beside=[(h, e) for h, e, _ in left], deaths=[(s - t0, ro) for s, ro in deaths if t0 <= s <= t1], maxhp={role[m]: v for m, v in mx.items()}, abs=ab, hits=C.Counter(), o_hits=C.Counter(),
            d=None, o=None, by={role[g] + str(g): [v[0][a:b], v[1][a:b], 1.75e6 if role[g] == 't' else 1.0e6] for g, v in by.items()}, boss=False, **{k: v[a:b] for k, v in A.items()})
        for s, e, x in thits:
            if t0 <= s <= t1: f['hits'][e] += x
        for s, e, x in ohits:
            if t0 <= s <= t1: f['o_hits'][e] += x
        out.append(f)
    return out
if __name__ == '__main__':
    F = []
    for sel in sys.argv[1:] or ['nMqTCFLx9XH31vG6#14']:
        try: x = one(sel)
        except (SystemExit, Exception) as e: print(sel, 'not cached', str(e)[:150]); continue
        F += x; print(sel, x[0]['spec'], len(x), [(round(f['at']), len(f['life']), len(f['beside']), round(f['fight_s'])) for f in x])
        print({k: round(v / 1e6) for k, v in x[0]['abs'].most_common(12)}, x[0]['maxhp'])
    pickle.dump(F, open(f'{W}/f_ref.pkl', 'wb'))
