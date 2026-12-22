"""i1903ep's replay of the offerings with one damage dealer sent for them while the route's last pull is drawn and fought.

usage: PYTHONPATH=../i1903eg python3 offerings_early.py DB RUN

The rules, speeds and use times are ../i1903ep/replay.py's (its functions are read from that file). The member leaves when the last route pull
before the offerings is chosen, from where the party stands then, and takes spawn after spawn whose way wakes no creature alive at that second (the
last pull's own creatures included). Its absence costs the pull its share of the party's damage (22%, a quarter of a five-member party less the
healer): `longer` is the seconds the fight gains by it. saved = i1903ep's replayed seconds - these - longer."""
import collections, os, re, sqlite3, statistics, sys
HERE = os.path.dirname(os.path.abspath(__file__))
src = open(f'{HERE}/../i1903ep/replay.py').read().rsplit('\nmain()', 1)[0]
exec(compile(src.replace("os.path.abspath(__file__)", "os.path.abspath(HERE0)").replace("HERE = ", "HERE0 = HERE0\nHERE = "), 'replay.py', 'exec'),
     dict_ := {'__name__': 'ep', 'HERE0': f'{HERE}/../i1903ep/replay.py'})
G, U, RALLY, seg, sim, parties, classify, SPAWNS = (dict_[k] for k in ('GATHER', 'URNS', 'RALLY', 'seg', 'simulate', 'parties', 'classify', 'HERE'))
SHARE = .22


def early(start, threats, secs, gathers, speed):
    """what one member gathers in secs from start, and where it is then"""
    pos, t, got = start, 0.0, []
    clear = lambda a, b: all(seg(a, b, p) > dict_['REACH'] for p in threats)
    while len(got) < gathers:
        c = [(math_dist(pos, v[:2]), k) for k, v in G.items() if k not in got and not v[2] and clear(pos, v[:2])]
        if not c: break
        d, k = min(c)
        if t + d / speed + 1.5 > secs + 10: break      # a use begun near the fight's end is finished after it
        t += d / speed + 1.5; pos = G[k][:2]; got.append(k)
    return got, pos, t


def math_dist(a, b): return ((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** .5


if __name__ == '__main__':
    db, run = sys.argv[1], int(sys.argv[2]); c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); P = parties(c, run)
    sp = [l.rstrip('\n').split('\t') for l in open(f'{HERE}/../i1903d/spawns-2825.tsv')][1:]
    hostile = {r[0] for r in c.execute("select distinct json_extract(payload,'$.entry') from event where run_id=? and feature='pull' and type='kill'", (run,))}
    tot = collections.defaultdict(list)
    print('| party | last pull before the offerings: from s | its s | gathered during it | longer s | i1903ep replay s | this s | saved s |\n' + '|---' * 8 + '|')
    for sfx in sorted(P):
        r = classify(c, run, sfx, P[sfx])
        if not r: continue
        g = [(t, ty, x, y, p) for t, _, f, ty, x, y, p in r['rows'] if f == 'gate']
        end = next((t for t, ty, x, y, p in g if ty == 'pick' and t > 200 and any(u > t and q == 'use' and w.get('result') == 'used' for u, q, _, _, w in g)), None)
        if end is None: continue
        x, y = next((x, y) for t, ty, x, y, p in g if t == end and ty == 'pick')
        lp = max((t, a, b) for t, _, f, ty, a, b, p in r['rows'] if f == 'pull' and ty == 'route_pull' and t < end)
        used = {p['spawn'] for t, ty, _, _, p in g if ty == 'use' and p.get('result') == 'used'}
        ng, nu = min(6, len(used & set(G))), len(used & set(U))
        def alive(at):
            killed = {p.get('spawn_id') for t, _, f, ty, _, _, p in r['rows'] if ty == 'kill' and t <= at}
            return [(float(s[3]), float(s[4])) for s in sp if int(s[1]) in hostile and int(s[0]) not in killed and '8' in s[6].split(',') and int(s[1]) != 241812]
        free = [((a, b), G[p['spawn']][:2]) for t, ty, a, b, p in g if ty == 'pick' and p['spawn'] in G and p['cost'] == 0]
        off = lambda T: [q for q in T if not any(seg(a, b, q) <= dict_['REACH'] for a, b in free)]
        T1 = off(alive(end)); speed = 6.2; secs = end - lp[0]
        got, pos, away = early(lp[1:], alive(lp[0]), secs, ng, speed)
        longer = SHARE * min(away, secs)
        base, _ = sim((x, y), set(), T1, ng, nu, speed, False)
        # the gathered ones are in hand and the member stands where it is at the fight's end
        body = src[src.index('def simulate'):src.index('def main')].replace("have = 1 if bush else 0", "have = 1 if bush else HAVE0").replace("pos = [start] * members", "pos = [start] * members; pos[2] = POS0")
        ns = dict(dict_, HAVE0=len(got), POS0=pos); exec(body, ns)
        new, _ = ns['simulate']((x, y), set(got), T1, ng, nu, speed, False)
        print(f"| {sfx} | {lp[0]:.0f} | {secs:.0f} | {len(got)} | {longer:.0f} | {base:.0f} | {new:.0f} | {base - new - longer:.0f} |")
        for k, v in (('got', len(got)), ('l', longer), ('b', base), ('n', new), ('s', base - new - longer), ('secs', secs)): tot[k].append(v)
    m = {k: statistics.mean(v) for k, v in tot.items()}
    print(f"| mean of {len(tot['s'])} | | {m['secs']:.0f} | {m['got']:.1f} | {m['l']:.0f} | {m['b']:.0f} | {m['n']:.0f} | {m['s']:.0f} |")
