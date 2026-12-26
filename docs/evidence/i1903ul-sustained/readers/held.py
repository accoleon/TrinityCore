"""Own buffs held at a blow, share of the seconds outside the bursts by creatures struck: 22980036, 26968381, all logs, ours. held.py DB SPEC [MIN]"""
from out import *
def act(s, spec):
    if s.name in LOGS:
        r = bp.ref_side(str(LAY), s.name, mc.runtime_root() / 'cache' / 'warcraftlogs')
        for g, q in r['members']:
            if q == spec: return {a: set(b_) for a, b_ in r['active'].get(g, [])}, set(r['recorded'])
        return {}, set()
    for g, m in s.mem.items():
        if mc.SPEC_NAMES.get(m[0]) == spec: return {a: set(b_) for a, b_ in s.active[str(g)]}, set()
if __name__ == '__main__':
    spec = sys.argv[2]; lim = float(sys.argv[3]) if len(sys.argv) > 3 else 6; T_ = []; rec = set()
    L = logs(spec); 
    for S in ([s for s in L if s.name == MAIN[0]], [s for s in L if s.name == MAIN[1]], L, ours(sys.argv[1])):
        n = C.Counter(); h = C.Counter()
        for s in S:
            a, r = act(s, spec); rec |= {SPELLS.name(x) for x in r}
            for x, (p, b_) in seconds(s, spec).items():
                if x in a:
                    n[b_] += 1
                    for q in {SPELLS.name(y) for y in a[x]}: h[b_, q] += 1
        T_.append((n, h))
    print('share of seconds, creatures', BINS, '| each: 229 269 all ours')
    rows = []
    for q in {k[1] for t in T_ for k in t[1]} & rec:
        v = [[100 * t[1][b_, q] / max(t[0][b_], 1) for t in T_] for b_ in range(4)]
        d = max(abs(w[2] - w[3]) for w in v)
        if d >= lim: rows.append((d, q, v))
    for d, q, v in sorted(rows, reverse=True): print(f'{q[:28]:28}', ' | '.join(' '.join(f'{x:4.0f}' for x in w) for w in v))
