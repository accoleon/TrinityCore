"""boss_fit.py WORK ARCHIVE.sqlite.zst...: every +24 pull of The Hoardmonger in the archives, with the model its party had learned by then and the creatures alive beside the boss,
projected by the tree's BotGatherProjection.h (docs/evidence/i1903nh/readers/project.cpp) to the second of the first death or the 90th, against what happened. Then BOSS_SCATTER by maximum likelihood."""
import json, math, sqlite3, subprocess, sys
from pathlib import Path
W = Path(sys.argv[1]); TREE = Path(__file__).resolve().parents[4]; SRC = TREE / 'src/server/game/Bots'; CPP = TREE / 'docs/evidence/i1903nh/readers/project.cpp'; HORIZON = 90
ROW = {241808: (122700, 0), 241809: (37504, 0), 241812: (311647, 310558), 241813: (87965, 17949), 241814: (49563, 0), 245855: (163490, 153689), 245567: (0, 0)}
KIT = {250: (.22, .28, .02, 0, 1.15), 268: (.33, .30, .041, 0, .58), 104: (.16, .09, 0, .041, 1.35)}; HEAL = {65: (.65, 1.22), 264: (.73, .99)}; POOL = {250: 1.64e6, 268: 1.4646e6, 104: 1.9e6}
def build(name, header, *flags):
    d = W / name; d.mkdir(parents=True, exist_ok=True)
    for h in ('BotGatherCasts.h', 'BotEnrageRules.h'): (d / h).write_text((SRC / h).read_text())
    (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n'); (d / 'BotGatherProjection.h').write_text(header)
    subprocess.run(['g++', '-std=c++20', '-O2', *flags, f'-I{d}', str(CPP), '-o', str(d / 'p')], check=True); return d / 'p'
def run(prog, lines, *args): return {l.split()[0]: [float(x) for x in l.split()[1:]] for l in subprocess.run([str(prog), *map(str, args)], input='\n'.join(lines) + '\n', text=True, capture_output=True, check=True).stdout.splitlines()}
def pulls():
    for n, a in enumerate(sys.argv[2:]):
        f = W / 'raw.sqlite'; [Path(str(f) + s).unlink(missing_ok=True) for s in ('', '-wal', '-shm')]
        subprocess.run(['zstd', '-dqf', a, '-o', str(f)], check=True); c = sqlite3.connect(f'file:{f}?mode=ro', uri=True)
        for ins, k in c.execute('select instance_id,id from keystone_run where map=2825 and level=24').fetchall():
            spec = dict((r, s) for r, s in c.execute('select role,spec from keystone_member where keystone_run=?', (k,)))
            S = [x for x, in c.execute('select spec from keystone_member where keystone_run=?', (k,))]; tank = next((s for s in S if s in KIT), None); heal = next((s for s in S if s in HEAL), None)
            for b, e, hp in c.execute('select c.begin_ms,c.end_ms,c.max_hp from creature_combat c join unit u on u.id=c.unit where u.entry=241812 and c.instance_id=? order by 1', (ins,)).fetchall():
                e = e or c.execute('select max(t) from damage_taken where instance_id=?', (ins,)).fetchone()[0]     # the set ended first
                if e - b < 8000 or not tank or not heal: continue
                L = [json.loads(p) for p, in c.execute("select payload from event_row where feature='pull' and type='capacity' and instance_id=? and t<? order by id", (ins, b))]
                d = next((p for p in reversed(L) if p['result'] == 'decide'), None); m = next((p for p in reversed(L) if p['result'] == 'learn'), d)
                if not d: continue
                dead = c.execute('select min(t) from damage_taken where instance_id=? and killed=1 and t between ? and ?', (ins, b, e + 500)).fetchone()[0]
                beside = []
                for u, en in c.execute('select u.id,u.entry from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry<>241812 and c.begin_ms<=? and (c.end_ms is null or c.end_ms>?)', (ins, b, b + 1000)).fetchall():
                    h = c.execute('select hp from creature_sample where unit=? and instance_id=? and t between ? and ? order by abs(t-?) limit 1', (u, ins, b - 3000, b + 3000, b)).fetchone()
                    if h and h[0] and en in ROW: beside.append((h[0], en, *ROW[en], 0, 0, 0, 0))
                yield dict(id=f'{n}_{ins}_{b}', at=a.split('evidence/')[-1].rsplit('/', 1)[0], ins=ins, tank=tank, heal=heal, sec=(e - b) / 1000, dead=(dead - b) / 1000 if dead else None, hp=hp, beside=beside,
                    d1=d['d1'] * m.get('damage_mult', d['damage_mult']) / d['damage_mult'], aoe=m['aoe_exp'], ph=m['party_heal'], own=m['other_own'])
def line(p):
    until = min(HORIZON, p['dead'] or p['sec']); kit = KIT[p['tank']]; h = HEAL[p['heal']]; T = [(p['hp'], 241812, *ROW[241812], 0, 0, 1, 0), *p['beside']]
    return ' '.join(map(str, [p['id'], POOL[p['tank']], .965e6, 1.0e6, p['d1'], p['aoe'], p['ph'], p['own'], *h, *kit, 0, .5, 0, until, .4, len(T)] + [y for x in T for y in x]))
new = (SRC / 'BotGatherProjection.h').read_text(); a = 'constexpr double BOSS_SCATTER'; assert new.count(a) == 1
tree, fit = build('tree', new), build('fit', new.replace(a, 'inline double BOSS_SCATTER'), '-DFIT')
P = list(pulls()); lines = [line(p) for p in P]; T = run(tree, lines); ch = lambda d: 1 - math.exp(-d); died = lambda p: p['dead'] and p['dead'] <= HORIZON
for p in P: print(f"{p['at']:22s} {p['ins']} tank {p['tank']} healer {p['heal']} beside {len(p['beside'])} | first death {p['dead'] and round(p['dead'])} of {p['sec']:.0f} s | chance to then or {HORIZON} s {100 * ch(T[p['id']][1]):.0f} %, the tank's {100 * ch(T[p['id']][2]):.0f} %")
for name, v in (('all', P), ('alone', [p for p in P if len(p['beside']) < 2]), ('beside a pack', [p for p in P if len(p['beside']) > 1])):
    if not v: continue
    print(name, f"pulls {len(v)}, first death within {HORIZON} s {sum(bool(died(p)) for p in v)}, expected {sum(ch(T[p['id']][1]) for p in v):.1f}")
    l = {}
    for s in [x / 100 for x in range(0, 101, 5)]:
        o = run(fit, lines, s); l[s] = sum(math.log(max(1e-12, ch(o[p['id']][1]))) if died(p) else -o[p['id']][1] for p in v)
    best = max(l, key=l.get); inside = [s for s in l if l[s] >= l[best] - 1.92]; print(f"  fit {best:.2f} (95 %: {inside[0]:.2f} to {inside[-1]:.2f}) loglik {l[best]:.1f}, at 0.55 {l[.55]:.1f}")
