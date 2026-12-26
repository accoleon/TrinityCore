"""Why a rate moves: outside the bursts, per set: seconds a key, hits a second, damage a hit, creatures struck by the party, share of seconds without an own hit,
and the same rate in the seconds with the incense and without. rate.py NAME=DB..."""
from held import *
import statistics as st
def main():
    T = [(a.split('=')[0], ours(a.split('=')[1])) for a in sys.argv[1:]]
    for spec in BIG:
        for lab, S in T:
            n = h = dm = tg = idle = 0; on = [0, 0]; off = [0, 0]; per = []
            for s in S:
                o = seconds(s, spec); b, _ = act(s, spec); hit = C.Counter(); dam = C.Counter()
                for d in s.dmg:
                    if d[1] == spec and int(d[0]) in o: hit[int(d[0])] += 1; dam[int(d[0])] += d[3]
                n += len(o); h += sum(hit.values()); dm += sum(dam.values()); tg += sum(len(s._tg[x]) for x in o); idle += sum(1 for x in o if not hit[x]); per.append(len(o))
                for x in o:
                    q = on if 1271545 in b.get(x, ()) else off
                    if x in b: q[0] += 1; q[1] += dam[x]
            print(f'{spec:18} {lab:4} seconds a key {st.median(per):5.0f} hits/s {h / n:5.2f} k a hit {dm / h / 1e3:5.1f} k/s {dm / n / 1e3:5.0f} creatures {tg / n:4.2f} no own hit {idle / n:.3f} | with incense {on[0] / max(1, on[0] + off[0]):.2f} of seconds')
if __name__ == '__main__': main()
