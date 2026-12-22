"""Two changes of which waiting packs the server asks its projection about, in the simulation of route pulls 1-12, 16-21 and 23-27 (the projection itself unchanged).
 pack     the overlap asks every pack of the next two route pulls, nearest first (now: the nearest pack of each)
 past     a gather goes past a pack it cannot hold and asks the next ones (now: it ends at the first refusal)
usage: python3 rules.py [samples]"""
import sys, statistics as st, simlib as Z, variants as V
OV1 = ("""                    cand = min((u for u in left if u[0] == n), key=lambda u: math.dist(pos, CEN[u]))
""", """                  for cand in sorted((u for u in left if u[0] == n), key=lambda u: math.dist(pos, CEN[u])):
""")
def snow_pack():
    return [("""                        u = min((u for u in left if u['n'] == n), key=dist)
                        if dist(u) <= 80 and project([[c[0], c[1], 0] for c in fight] + [[c[0], c[1], m['draw']] for c in new([u])], m, pools, 0): go = True; head = u; break
""", """                        for u in sorted((u for u in left if u['n'] == n), key=dist):
                            if dist(u) <= 80 and project([[c[0], c[1], 0] for c in fight] + [[c[0], c[1], m['draw']] for c in new([u])], m, pools, 0): go = True; head = u; break
                        if go: break
""")]
PAST2 = [("m['draw'] * MARGIN): break\n                    take.append(order[k])", "m['draw'] * MARGIN): continue\n                    take.append(order[k])")]
def first_pack(src):
    a = src.index("                for n in pulls[:ahead]:\n"); b = src.index("            if go:\n                take = sorted(choose"); block = src[a:b]
    lines = block.split('\n'); body = '\n'.join(('    ' + l) if l.strip() else l for l in lines[2:])
    new = "                for n in pulls[:ahead]:\n                    for cand in sorted((u for u in left if u[0] == n), key=lambda u: math.dist(pos, CEN[u])):\n" + body.rstrip() + "\n                    if go: break\n"
    return [(block, new)]
def past_choose():
    import re
    X = Z.X; src = (Z.EV / 'i1903ex/overlap_sim.py').read_text(); a = src.index('def choose('); b = src.index('def play('); s = src[a:b]
    s = s.replace("[[c[0], c[1], 0] for c in fighting]", "[[c[0], c[1], 0, 1] for c in fighting]")
    if PAST:
        i = s.index("    best = None\n"); s = s[:i] + """    def ok(s):
        cr = [[c[0], HP[c[0]], 0] for u in s for c in IDS[u]] + [[c[0], c[1], 0, 1] for c in fighting]
        if spirit is not None and not any(c[0] == H for c in cr): cr.append([H, HP[H], spirit])
        return project(cr, m, pools, m['draw'] * MARGIN) is None
    best = clos({head})
    for u in pool_units:
        if u not in best:
            s = clos(best | {u})
            if ok(s): best = s
    return best


"""
    exec(compile(s, 'overlap_sim', 'exec'), X.__dict__)
PAST = 0
def setup(pack, past):
    global PAST
    PAST = past; src = (Z.EV / 'i1903ex/overlap_sim.py').read_text(); src = src[src.index('def play('):src.index("if __name__ == '__main__':")]
    src = src.replace('[list(c[:2]) + [0] for c in fighting]', '[list(c[:2]) + [0, 1] for c in fighting]').replace("[[c[0], HP[c[0]], m['draw']] for u in group", '[[c[0], HP[c[0]], 0] for u in group')
    Z.install([] if not pack else first_pack(src), (snow_pack() if pack else []) + (PAST2 if past else [])); past_choose()
if __name__ == '__main__':
    Z.strikes(True); n = int(sys.argv[1]) if len(sys.argv) > 1 else 200; ms = V.M[:n]; q = V.q
    base = None
    for pack, past in ((0, 0), (1, 0), (0, 1), (1, 1)):
        setup(pack, past); r = [[f(m) for m in ms] for f in (V.first, V.snow, V.heart)]; tot = [sum(x) for x in zip(*r)]
        base = base or r + [tot]; diff = '; mean change, draws faster / slower: ' + ', '.join(f'{st.mean(v) - st.mean(b):+.0f} {sum(x < y for x, y in zip(v, b))}/{sum(x > y for x, y in zip(v, b))}' for v, b in zip(r + [tot], base))
        print(f'pack {pack} past {past}: ' + ' | '.join(f'{q(v):.0f} ({q(v, .1):.0f}-{q(v, .9):.0f})' for v in r + [tot]) + diff, flush=True)
