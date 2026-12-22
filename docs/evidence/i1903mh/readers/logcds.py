#!/usr/bin/env python3
"""logcds.py OUT.json [RUNS]: every cast of a cooldown of 30 s or more by the players of the logged +24 runs (raider.io ids), with the wave of first hits it
falls in, the second after that wave's first damage, the creatures alive in the fight, the time it stood ready and the other members' cooldowns within 20 s."""
import sys, json, collections as C, importlib.machinery, importlib.util
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight')
sys.path[:0] = [str(ROOT / 'tools/lib'), str(ROOT / 'dev-tools/wowdb2')]
l = importlib.machinery.SourceFileLoader('mpc', str(ROOT / 'tools/mplus-compare/mplus-compare')); s = importlib.util.spec_from_loader('mpc', l)
mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
import wowdb2
DB = str(ROOT / 'data/dbc/enUS')
BASE = C.defaultdict(float)
for r in wowdb2.open_table('SpellCooldowns', directory=DB).records:
    BASE[r['SpellID']] = max(BASE[r['SpellID']], (r.get('RecoveryTime') or 0) / 1000, (r.get('CategoryRecoveryTime') or 0) / 1000)
cat = {r['SpellID']: r.get('ChargeCategory') for r in wowdb2.open_table('SpellCategories', directory=DB).records if r.get('ChargeCategory')}
CHG = {r['ID']: (r.get('ChargeRecoveryTime') or 0) / 1000 for r in wowdb2.open_table('SpellCategory', directory=DB).records}
cd = lambda a: max(BASE[a], CHG.get(cat.get(a), 0))
RUNS = sys.argv[2].split(',') if len(sys.argv) > 2 else ['26968381', '26582959', '26019547', '26976463', '27177711', '27217303', '27263458', '27596246']


def waves(first):
    """[(t, creatures)]: groups of first hits less than 8 s apart with three creatures, or a boss."""
    out = []
    for t, k, boss in sorted(first):
        if out and t - out[-1][2] < 8:
            out[-1][1] += 1; out[-1][2] = t; out[-1][3] |= boss
        else:
            out.append([t, 1, t, boss])
    return out


def spans(life):
    """The fight's stretches: from a first hit to the last hit of the creatures that overlap it, 4 s apart at most."""
    out = []
    for a, b in sorted((v[0], v[1]) for v in life.values()):
        if out and a <= out[-1][1] + 4: out[-1][1] = max(out[-1][1], b)
        else: out.append([a, b])
    return out


def main():
    cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs'); res = []
    for rid in RUNS:
        try:
            try: r = mpc.resolve_ref(rid, cache)
            except mpc.Fail:
                d = json.load(open(ROOT / f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json'))
                r = mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}", cache)
            pl = r.players(); end = r.fs(r.end_ms) if r.end_ms else 2400
            dm = mpc.ref_player_damage(r, 0, end); casts = mpc.ref_player_casts(r, 0, end, 300); act, names = r.master()
        except mpc.Fail as e:
            print('skip', rid, str(e)[:160]); continue
        life = {}
        for v in dm.values():
            for x in v:
                a = life.setdefault(x[5], [x[0], x[0], 0]); a[0] = min(a[0], x[0]); a[1] = max(a[1], x[0]); a[2] += x[2]
        bossn = ('The Hoardmonger', 'Sentinel of Winter', 'Nalorakk')
        isboss = lambda k: act[int(k.split('.')[0])].get('name') in bossn
        w = waves([(v[0], k, isboss(k)) for k, v in life.items() if v[2] > 200000])
        uses = []
        for g, v in casts.items():
            sp = pl[g]['spec'].split('-')[-1] if pl[g]['spec'] else '?'
            last = {}
            for t, a, tgt, e in v:
                if cd(a) < 30: continue
                pw = [x for x in w if x[0] <= t + 0.5]; x = pw[-1] if pw else [0, 0, 0, False]
                nw = next((y for y in w if y[0] > t + 0.5), None)
                alive = [k for k, z in life.items() if z[0] <= t <= z[1]]
                dying = [z[1] - t for k, z in life.items() if z[0] <= t <= z[1]]
                uses.append(dict(spec=sp, cls=pl[g]['cls'], spell=a, name=names.get(a, '?'), t=round(t, 1), pull=w.index(x) + 1 if pw else 0, at=round(t - x[0], 1), alive=len(alive),
                                 boss=any(isboss(k) for k in alive), next_in=round(nw[0] - t, 1) if nw else None, next_n=nw[1] if nw else 0,
                                 gap=round(t - last[a], 1) if a in last else None, left=round(max(dying), 1) if dying else 0))
                last[a] = t
        for u in uses:
            u['with'] = sorted({z['cls'][:4] + ':' + z['name'] for z in uses if (z['cls'], z['spell']) != (u['cls'], u['spell']) and z['cls'] != u['cls'] and abs(z['t'] - u['t']) <= 10})
        res.append(dict(run=rid, ref=r.label, end=end, specs=[p['spec'] for p in pl.values()], waves=w, uses=uses, fights=spans(life), life=[v for v in life.values()]))
        print(rid, r.label, round(end), [p['spec'] for p in pl.values()], len(uses))
    json.dump(res, open(sys.argv[1], 'w'))


if __name__ == '__main__':
    main()
