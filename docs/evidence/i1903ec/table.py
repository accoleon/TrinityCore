"""One full application of each spell, in whole ticks: the reference's (sum of its tick sizes over the size of its first tick),
and what the core deals at the same period and duration before and after the change.
fresh: applied, never refreshed, ran out. refreshed: refreshed exactly once at `at` ms, ran out; ticks from application to end.
before: floor(duration / period), the timer reset by a refresh of a spell without the pandemic attribute, and every pandemic
refresh extended by the whole 30 %. Rip and Dreadful Wound get no refreshed row: their duration differs per cast. Usage: table.py EV.pickle"""
import bisect, collections, pickle, statistics as st, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2"); import wowdb2
ev = pickle.load(open(sys.argv[1], "rb"))
want = [1079, 155722, 441812, 1244079, 391356, 262115, 61295, 382024, 1287663, 1234846, 1235125, 1238439, 1235549]
nm = wowdb2.open_table("SpellName")
stack = {r.get("SpellID"): r.get("CumulativeAura") for r in wowdb2.open_table("SpellAuraOptions").records}
A = {r.get("SpellID"): [(r.get(f"Attributes{k+1}") or 0) & 0xffffffff for k in range(16)] for r in wowdb2.open_table("SpellMisc").records if r.get("SpellID") in want}
size = lambda e: (e.get("unmitigatedAmount") or e.get("amount", 0) + e.get("absorbed", 0) + e.get("overheal", 0)) / (2 if e.get("hitType") == 2 else 1)
K = lambda e: (e["abilityGameID"], e.get("sourceID"), e.get("sourceInstance", 0), e.get("targetID"), e.get("targetInstance", 0))
def core(p, d, at, i, new):
    """ticks dealt by an aura of duration d refreshed at `at` (None: never)"""
    pand, ini, stk = A[i][13] & 0x100000, A[i][5] & 0x200, (stack.get(i) or 0) > 1
    fl = lambda x: float(int(x + .02))   # the logged period jitters by a few ms
    n = 1.0 if ini else 0.0
    if at is None: return n + (d / p if new else fl(d / p))
    done = fl(at / p); timer = max(at - done * p, 0); rem = max(d - at, 0)
    if new:
        if pand: left = d + min(rem, .3 * d)
        elif stk or ini: left = d
        else: left = d + p - timer
        return n + done + (left + timer) / p
    if pand: return n + done + fl(1.3 * d / p)
    if stk: return n + done + min(fl((d + timer) / p), fl(d / p) + n)
    return n + done + fl(d / p) + n
F = collections.defaultdict(list); G = collections.defaultdict(list)
for c, l in ev.items():
    tk = collections.defaultdict(dict); rows = collections.defaultdict(set)
    for e in l:
        if e.get("abilityGameID") not in want: continue
        y = e["type"]
        if y in ("damage", "heal") and e.get("tick"): tk[K(e)].setdefault(e["timestamp"], e)
        elif y in ("removedebuff", "removebuff"): rows[K(e)].add((e["timestamp"], "r"))
        elif y in ("applydebuff", "applybuff"): rows[K(e)].add((e["timestamp"], "a"))
        elif y in ("refreshdebuff", "refreshbuff", "applydebuffstack", "applybuffstack"): rows[K(e)].add((e["timestamp"], "f"))
    for k, R in rows.items():
        R = sorted(R); T = tk[k]
        for j, (t, y) in enumerate(R):
            if y != "a": continue
            m = j + 1; f = []
            while m < len(R) and R[m][1] == "f": f.append(R[m][0]); m += 1
            if m >= len(R) or R[m][1] != "r" or len(f) > 1: continue
            r = R[m][0]; x = [T[u] for u in sorted(T) if t - 60 <= u <= r + 60]
            if len(x) < 3 or abs(x[-1]["timestamp"] - r) > 60: continue
            iv = [b["timestamp"] - a["timestamp"] for a, b in zip(x, x[1:])]
            p = st.median(iv[:-1]) if len(iv) > 1 else iv[0]
            if p < 200: continue
            z = st.median(size(e) for e in x[:-1])
            if not z: continue
            last = min(1.2, size(x[-1]) / z)
            total = len(x) - 1 + last
            if f:
                if f[0] - t < 100 or r - f[0] < 1000: continue
                G[k[0]].append((p, f[0] - t, total))
            else: F[k[0]].append((p, r - t, total))
D = {}
print(f"{'spell':32}{'case':10}{'n':>4}{'period':>8}{'duration':>9}{'reference':>10}{'before':>8}{'after':>7}   (median period; mean totals in whole ticks)")
for i in want:
    if F[i]:
        d = D[i] = st.multimode(round(x[1] / 100) * 100 for x in F[i])[0]
        v = [x for x in F[i] if abs(x[1] - d) < 100]
        print(f"{i:8} {nm.id(i).get('Name'):23}{'fresh':10}{len(v):4}{st.median(x[0] for x in v):8.0f}{d:9}{st.mean(x[2] for x in v):10.2f}{st.mean(core(x[0], d, None, i, 0) for x in v):8.2f}{st.mean(core(x[0], d, None, i, 1) for x in v):7.2f}")
    if G[i] and i in D:
        v = [x for x in G[i] if x[1] < D[i]]
        if v and i not in (1079, 441812): print(f"{i:8} {nm.id(i).get('Name'):23}{'refreshed':10}{len(v):4}{st.median(x[0] for x in v):8.0f}{D[i]:9}{st.mean(x[2] for x in v):10.2f}{st.mean(core(x[0], D[i], x[1], i, 0) for x in v):8.2f}{st.mean(core(x[0], D[i], x[1], i, 1) for x in v):7.2f}")
