"""bosses.py RAW BASE_HEADER WORK: every recorded pull of the three bosses of map 2825 (RAW/<archive>.sqlite), with the model the party had learned by then, projected by the base's
header and by the tree's: the chance of a member's death to the second the pull ended or its first member died, and to the boss's death, against what happened. Then BOSS_SCATTER by
maximum likelihood, over all, by archive and by boss."""
import collections as C, json, math, sqlite3, subprocess, sys
from pathlib import Path
RAW, BASE, W = map(Path, sys.argv[1:4]); HERE = Path(__file__).resolve().parent; SRC = HERE.parents[3] / 'src/server/game/Bots'
ROW = {'The Hoardmonger': (241812, 311647, 310558), 'Sentinel of Winter': (244100, 203537, 132512), 'Nalorakk': (246404, 192633, 240211)}
KIT = {250: (.22, .28, .02, 0, 1.15), 268: (.33, .30, .041, 0, .58)}; REACH = {65: (.64, 1.22), 264: (.75, .99)}; POOL = {250: 1.64e6, 268: 1.4646e6}
RUNS = [('mj', 3), ('jx', 3), ('ks', 4)]
def build(name, header, *flags):
    d = W / name; d.mkdir(parents=True, exist_ok=True)
    for h in ('BotGatherCasts.h', 'BotEnrageRules.h'): (d / h).write_text((SRC / h).read_text())
    (d / 'Define.h').write_text('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n'); (d / 'BotGatherProjection.h').write_text(header)
    subprocess.run(['g++', '-std=c++20', '-O2', *flags, f'-I{d}', str(HERE / 'project.cpp'), '-o', str(d / 'p')], check=True); return d / 'p'
def libs():
    new = (SRC / 'BotGatherProjection.h').read_text(); a = 'constexpr double BOSS_SCATTER'; assert new.count(a) == 1
    return build('base', BASE.read_text(), '-DBASE'), build('tree', new), build('fit', new.replace(a, 'inline double BOSS_SCATTER'), '-DFIT')
def run(prog, lines, *args): return {l.split()[0]: [float(x) for x in l.split()[1:]] for l in subprocess.run([str(prog), *map(str, args)], input='\n'.join(lines) + '\n', text=True, capture_output=True, check=True).stdout.splitlines()}
def pulls():
    for key, r in RUNS:
        c = sqlite3.connect(f'file:{RAW}/{key}.sqlite?mode=ro', uri=True); last = C.defaultdict(list)
        for t, p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and feature='pull' and type='capacity' order by id", (r,)):
            p = json.loads(p)
            if p['result'] in ('decide', 'learn'): last[p['instance_id']].append((t, p))
        for i, ins, n, a, b, res in c.execute("select id,instance_id,name,opened_ms,ended_ms,result from encounter where run_id=? and map=2825 order by opened_ms", (r,)).fetchall():
            q = [(t, p) for t, p in last[ins] if t < a]; d = next(p for t, p in reversed(q) if p['result'] == 'decide'); m = next((p for t, p in reversed(q) if p['result'] == 'learn'), d)
            role = {x: s for x, s in c.execute("select role,spec from encounter_player where encounter=?", (i,))}
            dead = c.execute("select min(t_ms),count(*) from encounter_death where encounter=? and guid in (select guid from encounter_player where encounter=?)", (i, i)).fetchone()
            hp = c.execute("select max_health from encounter_target where encounter=? and entry=?", (i, ROW[n][0])).fetchone()[0]
            yield dict(id=f'{key}{i}', key=key, lv=d['key_level'], ins=ins, boss=n, sec=(b - a) / 1000, res=res, tank=role['tank'], heal=role['healer'], dead=(dead[0] - a) / 1000 if dead[0] else None, hp=hp,
                d1=d['d1'] * m.get('damage_mult', d['damage_mult']) / d['damage_mult'], aoe=m['aoe_exp'], ph=m['party_heal'], reach=m['other_reach'], own=m.get('other_own') if key == 'mj' else 1.0, tr=m['tank_reach'])
def line(p, until, extra=()):
    k = 1.1 ** (p['lv'] - 24); e, t, o = ROW[p['boss']]; kit = KIT[p['tank']]; sp = REACH[p['heal']]
    T = [(p['hp'], e, t * k, o * k, 0, 0, 1, 0), *extra]
    return ' '.join(map(str, [p['id'], POOL[p['tank']], .965e6, 1.0e6, p['d1'], p['aoe'], p['ph'], p['own'], p['reach'] if p['key'] == 'mj' else sp[0], sp[1], kit[0], *kit[1:], 0, .5, 0, until, .4, len(T)] + [y for x in T for y in x]))
ch = lambda d: 100 * (1 - math.exp(-d))
def loglik(ps, out): return sum(math.log(max(1e-12, 1 - math.exp(-out[p['id']][1]))) if p['dead'] else -out[p['id']][1] for p in ps)
def main():
    base, tree, fit = libs(); P = list(pulls()); seen = [line(p, p['dead'] or p['sec']) for p in P]; whole = [line(p, 0) for p in P]
    b, t, B, T = run(base, seen), run(tree, seen), run(base, whole), run(tree, whole)
    print('pull | seconds, result, first death | chance to that second: base, tree | to the boss\'s projected death: base, tree | the tank\'s part')
    for p in P: i = p['id']; print(f"{p['key']} +{p['lv']} {p['boss']:18s} {p['sec']:4.0f} s {p['res']:4s} {('death at %.0f s' % p['dead']) if p['dead'] else '-':14s} | {ch(b[i][1]):3.0f} % {ch(t[i][1]):3.0f} % | {B[i][0]:.0f} s {ch(B[i][1]):3.0f} % {ch(T[i][1]):3.0f} % | {ch(T[i][2]):.0f} %")
    print('group | pulls, with a death | expected: base, tree | Brier: base, tree')
    G = C.defaultdict(list)
    for p in P:
        for g in (('all',), (p['key'], p['lv']), (p['boss'],)): G[g].append(p)
    for g, v in G.items():
        e = lambda o: sum(ch(o[p['id']][1]) / 100 for p in v); br = lambda o: sum((ch(o[p['id']][1]) / 100 - bool(p['dead'])) ** 2 for p in v) / len(v)
        print(*g, f"| {len(v)} {sum(bool(p['dead']) for p in v)} | {e(b):.1f} {e(t):.1f} | {br(b):.3f} {br(t):.3f}")
    S = [x / 100 for x in range(0, 131, 5)]; O = {s: run(fit, seen, s) for s in S}
    for g, v in G.items():
        l = {s: loglik(v, O[s]) for s in S}; best = max(l, key=l.get); inside = [s for s in S if l[s] >= l[best] - 1.92]
        print('fit', *g, f"best {best:.2f} (95 %: {inside[0]:.2f} to {inside[-1]:.2f}) loglik {l[best]:.1f}, at 1.00 {l[1.0]:.1f}")
if __name__ == '__main__': main()
