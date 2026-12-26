"""Does Warding Incense 1271545 raise a blow? The mean of every spell's hits, split by place, spell id and critical strike, with the buff (the keys after the change)
over without it (the control keys): the median ratio over the cells with 20 hits and more on both sides, weighted by damage; a spell of the logs the same way. vers.py CONTROL.. -- AFTER"""
from held import *
def cells(S, spec, want):
    a = C.defaultdict(lambda: [0, 0])
    for s in S:
        b, _ = act(s, spec); own = seconds(s, spec)
        for d in s.dmg:
            x = int(d[0])
            if d[1] == spec and x in own and x in b and (1271545 in b[x]) == want and d[3] > 0:
                q = a[own[x][0], d[2], d[6]]; q[0] += 1; q[1] += d[3]
    return a
def ratio(on, off):
    r = []
    for k in on:
        if k in off and on[k][0] >= 20 and off[k][0] >= 20: r.append(((on[k][1] / on[k][0]) / (off[k][1] / off[k][0]), min(on[k][1], off[k][1])))
    r.sort(); t = sum(w for _, w in r); c = 0
    for v, w in r:
        c += w
        if c >= t / 2: return f'{v:.3f} ({len(r)} cells)'
    return '-'
def main():
    i = sys.argv.index('--'); ctl = [s for p in sys.argv[1:i] for s in ours(p)]; aft = ours(sys.argv[i + 1])
    for spec in BIG:
        print(f'{spec:18} after with / control without {ratio(cells(aft, spec, True), cells(ctl, spec, False))}   after with / after without {ratio(cells(aft, spec, True), cells(aft, spec, False))}   after without / control without {ratio(cells(aft, spec, False), cells(ctl, spec, False))}')
if __name__ == '__main__': main()
