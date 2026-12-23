#!/usr/bin/env python3
"""abil.py SPEC DB[:RUNS] [RUNIDS]: every ability of one specialization, the reference log, the other logs of the same specialization and our parties:
casts per combat minute, hits per cast, median noncritical hit that did not kill, critical share, damage per combat second.
Rows are ranked by the damage per combat second missing against the reference."""
import sys, json, collections as C, statistics as S, importlib.machinery, importlib.util
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight')
sys.path[:0] = [str(ROOT / 'tools/lib'), str(ROOT / 'dev-tools/wowdb2')]
l = importlib.machinery.SourceFileLoader('mpc', str(ROOT / 'tools/mplus-compare/mplus-compare')); s = importlib.util.spec_from_loader('mpc', l)
mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
RUNS = ['26968381', '26582959', '26019547', '26976463', '27177711', '27217303', '27263458', '27596246']


def refs(runs=RUNS):
    cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')
    for rid in runs:
        try:
            try: r = mpc.resolve_ref(rid, cache)
            except mpc.Fail:
                d = json.load(open(ROOT / f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json'))
                r = mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}", cache)
            yield rid, r, r.fs(r.end_ms) if r.end_ms else 2400
        except mpc.Fail as e:
            print('skip', rid, str(e)[:120], file=sys.stderr)


def ref_side(r, end, spec):
    """(damage [(t, spell, amount, pet, crit, target, killed)], casts [(t, spell)]) of the players of the specialization."""
    pl = r.players(); own = r.owner(); act, _ = r.master(); fr = set(pl) | set(own); out = {}
    ids = [a for a, p in pl.items() if p['spec'] == spec]
    for i in ids: out[i] = ([], [])
    if not ids: return []
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] != 'damage': continue
        src = e.get('sourceID'); o = src if src in pl else own.get(src)
        if o not in out or e.get('targetID') in fr: continue
        out[o][0].append((r.fs(e['timestamp']), 0 if e.get('abilityGameID') == 1 else e.get('abilityGameID'), e.get('amount', 0) + e.get('absorbed', 0),
                          act[src].get('gameID', 0) if src != o else 0, e.get('hitType') == 2, f"{e['targetID']}.{e.get('targetInstance', 0)}", bool(e.get('overkill'))))
    for a, v in mpc.ref_player_casts(r, 0, end).items():
        if a in out: out[a][1].extend((t, x) for t, x, _, _ in v)
    return list(out.values())


def our_side(o, spec, level=None):
    res = []
    for P in o.parties(level):
        end = P.last
        for g, m in P.members.items():
            if m['spec'] != spec: continue
            f = lambda t: (t - P.start) / 1000
            dm = [(f(t), d.get('spell') or 0, d.get('amount') or 0, d.get('source_entry') or 0, bool(d.get('crit')), d.get('target_guid', ''), bool(d.get('killed')))
                  for t, _, d in o.rows([g], 'damage', 'done', P.start, end, P.run) if d.get('target_entry') and not d.get('reflected')]
            cs = [(f(t), x) for t, x, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, end, ('rotation', 'heal', 'cooldown', 'kick')))]
            res.append((dm, cs))
    return res


def table(sides, names):
    ab = C.defaultdict(lambda: [0, 0, [], 0, 0]); secs = 0; bins = 0; hit = 0; tot = 0
    for dm, cs in sides:
        secs += mpc.combat_seconds([d[0] for d in dm]) if dm else 0
        b = C.defaultdict(set)
        for t, s, a, pet, cr, tg, k in dm:
            x = ab[('pet ' if pet else '') + names(s)]; x[0] += a; x[1] += 1; x[3] += cr; tot += a
            if not cr and not k and a: x[2].append(a)
            b[int(t)].add(tg)
        bins += len(b); hit += sum(map(len, b.values()))
        for t, s in cs: ab[names(s)][4] += 1
    return ab, secs, hit / bins if bins else 0, tot


def main():
    spec, db = sys.argv[1], sys.argv[2]; sp = mpc.Spells(); R = {}
    allr = list(refs(sys.argv[3].split(',') if len(sys.argv) > 3 else RUNS))
    for rid, r, end in allr:
        v = ref_side(r, end, spec)
        if v: sp.names.update({k: n for k, n in r.master()[1].items() if n}); R[rid] = v
    main_id = next(iter(R)); others = [x for k, v in R.items() if k != main_id for x in v]
    T = [table(R[main_id], sp.name), table(others, sp.name), table(our_side(mpc.Ours(db), spec), sp.name)]
    print(spec, 'reference', main_id, 'others', [k for k in R if k != main_id])
    for n, t in zip(('ref', 'others', 'ours'), T): print(f'{n}: combat {t[1]:.0f} s, targets a second {t[2]:.2f}, damage a combat second {t[3] / max(t[1], 1) / 1000:.1f}k')
    keys = set().union(*[t[0] for t in T]); rows = []
    for k in keys:
        c = []
        for t in T:
            x = t[0].get(k)
            if not x or not t[1]: c.append(None); continue
            c.append((x[4] / t[1] * 60, x[1] / x[4] if x[4] else x[1] / t[1] * 60, S.median(x[2]) if x[2] else 0, x[3] / x[1] * 100 if x[1] else 0, x[0] / t[1] / 1000, x[1] / t[1] * 60))
        rows.append((k, c, (c[0][4] if c[0] else 0) - (c[2][4] if c[2] else 0)))
    print(f"{'ability':30s} | " + ' | '.join(f'{n:^43s}' for n in ('ref: cast/min hits/min hit crit% k/s', 'other logs', 'ours')) + ' | hit ratio | missing k/s')
    for k, c, d in sorted(rows, key=lambda x: -x[2]):
        if max((x[4] if x else 0) for x in c) < 0.4 and max((x[0] if x else 0) for x in c) < 0.5: continue
        f = lambda x: f'{x[0]:6.2f} {x[5]:8.1f} {x[2]:10.0f} {x[3]:5.1f} {x[4]:8.1f}' if x else ' ' * 41
        print(f'{k[:30]:30s} | ' + ' | '.join(f'{f(x):43s}' for x in c) + ' | ' + (f'{c[2][2] / c[0][2]:9.2f}' if c[0] and c[2] and c[0][2] else ' ' * 9) + f' | {d:8.1f}')


if __name__ == '__main__': main()
