"""opening.py OUTDIR DB|log ID...: from 20 s before a boss's first blow to 30 s after it, second by second, for stored logs and for our archives: the tank's and the boss's
place, the carried creatures (alive, at the tank, at the boss, health), every member's distance from the boss, every cast, the damage by member. One table a fight goes to OUTDIR,
one summary line a fight to stdout."""
from boss import *
import math
AT = 10
def series(P, k, lo, hi): return {int(p[0]): p for p in P.get(k, []) if lo <= p[0] <= hi}
def last(sr, t, tol=6):
    return next((sr[u] for d in range(tol) for u in (t - d, t + d) if u in sr), None)
def fight_of(s, e, mem, pos, ent, first, foes, boss):
    a = first; lo, hi = a - 22, a + 32
    B = series(pos, boss, lo, hi); T = {q: series(pos, k, lo, hi) for q, k in mem.items()}
    tank = next(q for q in T if q in ('DeathKnight-Blood', 'Warrior-Protection', 'Paladin-Protection', 'Druid-Guardian', 'Monk-Brewmaster', 'DemonHunter-Vengeance'))
    # carried: struck by the party from 45 s before to 12 s after the first blow, and seen alive after it
    times = C.defaultdict(list)
    for d in s.dmg:
        if a - 45 <= d[0] <= a + 30 and d[4] != boss: times[d[4]].append(d[0])
    car = [k for k, v in times.items() if max(v) > a and min(v) < a + 12 and (ent(k) or 0) not in BOSS]
    F = {k: series(pos, k, lo - 10, hi) for k in car}; full = {k: max((p[5] for p in v.values()), default=0) for k, v in F.items()}
    car = [k for k in car if full[k] > 2e6]
    rows = []; ds = lambda p, q: math.dist(p[1:3], q[1:3]) if p and q else None
    D = C.defaultdict(C.Counter); K = C.defaultdict(list)
    for d in s.dmg:
        if a - 20 <= d[0] < a + 30: D[int(math.floor(d[0] - a))][d[1]] += d[3] / 1e6
    for c in s.casts:
        if a - 20 <= c[0] < a + 30: K[int(math.floor(c[0] - a))].append((c[1], nm(c[2], s)))
    for t in range(-20, 30):
        sec = int(a + t); tp, bp = last(T[tank], sec), last(B, sec)
        al = [k for k in car if last(F[k], sec) and last(F[k], sec)[4] > 0 and (max(times[k]) > a + t or s.name != 'log')]
        dt = [ds(last(F[k], sec), tp) for k in al]; db = [ds(last(F[k], sec), bp) for k in al]
        at = sum(x is not None and x <= AT for x in dt); ab = sum(x is not None and x <= AT for x in db)
        hp = st.mean([last(F[k], sec)[4] / max(full[k], 1) for k in al]) if al else 0
        rows.append(dict(t=t, tb=ds(tp, bp), n=len(al), at=at, ab=ab, hp=hp, tp=tp, bp=bp, m={q: ds(last(T[q], sec), bp) for q in T}, D=D[t], K=K[t]))
    return tank, rows
def nm(i, s=None): return ((getattr(s, 'names', None) or {}).get(i) or SPELLS.name(i)) if i else 'Melee'
def dump(out, label, tank, rows, s):
    with open(out, 'w') as f:
        print(label, '\n t  tank-boss alive @tank @boss hp% | distance from the boss by member | damage M by member | casts', file=f)
        Q = sorted(rows[0]['m']); g = lambda x: '  -' if x is None else f'{x:3.0f}'
        print('members:', ', '.join(Q), file=f)
        for r in rows:
            xy = lambda p: f'({p[1]:.0f},{p[2]:.0f})' if p else '-'
            print(f"{r['t']:3} {g(r['tb'])} {xy(r['tp'])} {xy(r['bp'])} {r['n']:2} {r['at']:2} {r['ab']:2} {r['hp']*100:3.0f} | {' '.join(g(r['m'][q]) for q in Q)} | {' '.join(f'{r['D'][q]:4.1f}' for q in Q)} | " + '; '.join(f'{q[:3]}:{n}' for q, n in r['K']), file=f)
MAJ = {"Goremaw's Bite", 'Shadow Blades', 'Shadow Dance', 'Secret Technique', 'Colossus Smash', 'Avatar', 'Bladestorm', 'Stormkeeper', 'Ascendance', 'Ancestral Swiftness', 'Dancing Rune Weapon'}
def summary(label, tank, rows, s):
    R = {r['t']: r for r in rows}; g = lambda x: '-' if x is None else f'{x:.0f}'
    d10 = C.Counter()
    for t in range(10): d10.update(R[t]['D'])
    b10 = sum(sum(R[t]['D'].values()) for t in range(-10, 0))
    ready = next((t for t in range(-20, 30) if R[t]['n'] and R[t]['ab'] >= .8 * R[t]['n'] and (R[t]['tb'] or 99) <= 12), None)
    mj = [f"{q[:3]} {n} {r['t']}" for r in rows for q, n in r['K'] if n in MAJ and -12 <= r['t'] < 20]
    print(f"{label:26} n {R[0]['n']} @boss t0/3/6/10/15 {'/'.join(str(R[t]['ab']) for t in (0,3,6,10,15))} @tank {'/'.join(str(R[t]['at']) for t in (-5,0,3,6,10))} whole at {ready} hp0 {R[0]['hp']*100:.0f}% tank-boss {'/'.join(g(R[t]['tb']) for t in (-10,-5,0,5,10))}"
          f" | M 0-10 {sum(d10.values()):.0f} = " + ' '.join(f'{q[:3]}{q.split("-")[1][:2]} {v:.1f}' for q, v in d10.most_common()) + f' ; -10-0 {b10:.0f}'
          + '\n      from boss at -10/-5/0/3/6/10: ' + ' '.join(f"{q[:3]} {'/'.join(g(R[t]['m'][q]) for t in (-10,-5,0,3,6,10))}" for q in R[0]['m']) + '\n      ' + ', '.join(mj))
    return sum(d10.values()), ready
def ours(db):
    d = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    for s in load_ours(db, 'blood'):
        F = fights(s)
        for e, w in F.items():
            a = w[0]; lo, hi = s.st + int((a - 55) * 1000), s.st + int((a + 33) * 1000); pos = C.defaultdict(list)
            for t, u, x, y, h, m in d.execute('select t,unit,x,y,hp,max_hp from creature_sample where instance_id=? and t between ? and ? order by t', (s.inst, lo, hi)): pos[u].append(((t - s.st) / 1000, x / 100, y / 100, 0, h or 0, m or 0))
            mem = {}
            for g_, (sp, n) in s.mem.items():
                q = mc.SPEC_NAMES.get(sp); mem[q] = 'm%d' % g_
                for t, x, y in d.execute('select t,x,y from member_sample where guid=? and t between ? and ? order by t', (g_, lo, hi)): pos['m%d' % g_].append(((t - s.st) / 1000, x / 100, y / 100, 0, 1, 1))
            boss = next(k for k, v in s.ent.items() if v == e)
            yield s, e, mem, pos, s.ent.get, a, boss
def log(i):
    L = load_ref(i); r = ref(i); pos = {k: v for k, v in r.positions().items()}; pl = r.players()
    keyed = {}
    for a, p in pl.items():
        keyed[p['spec']] = f'{a}.0' if f'{a}.0' in pos else f'{a}.1'
    for e, w in fights(L).items():
        boss = next(k for k, v in L.ent.items() if v == e)
        yield L, e, keyed, pos, L.ent.get, w[0], boss
if __name__ == '__main__':
    out = sys.argv[1]; os.makedirs(out, exist_ok=True); res = C.defaultdict(list)
    for a in sys.argv[2:]:
        try: G = list(ours(a) if a.endswith('.sqlite') else log(a))
        except BaseException as x: print('no', a, repr(x)[:120]); continue
        for s, e, mem, pos, ent, first, boss in G:
            if e == 244889: continue
            label = f"{os.path.basename(a)[:10]}{'-' + s.name if s.name != 'log' else ''} {BOSS[e].split()[-1]}"
            try: tank, rows = fight_of(s, e, mem, pos, ent, first, None, boss)
            except StopIteration: print(label, 'no tank or unit'); continue
            dump(f"{out}/{label.replace(' ', '-')}.txt", label, tank, rows, s); res[e].append((label, tank, rows, s))
    for e in res:
        print('\n##', BOSS[e])
        for x in res[e]: summary(*x)
