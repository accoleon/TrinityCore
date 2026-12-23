"""squall.py PICKLEDIR KEY...: The Winter Squall 250478 in each key: when it is first struck, when the last other creature of that time dies, when it dies, its health,
the party's damage a second from its first strike to its death, and the seconds it is the only creature left.
PICKLEDIR: one pickle per key of docs/evidence/i1903rg/readers/mj.py."""
import sys, pickle, collections as C
for k in sys.argv[2:]:
    P = pickle.load(open(f"{sys.argv[1]}/{k}.pkl", "rb")); first, last, S = {}, {}, None; d = C.Counter(); own = 0
    for e in P["ev"]:
        x = e[4]
        if e[2] == "damage" and e[3] == "done" and x.get("target_entry") and x["target_entry"] != 246591:
            g = x["target_guid"]; first.setdefault(g, e[0]); last[g] = e[0]; d[int(e[0])] += x.get("amount") or 0
            if x["target_entry"] == 250478: S = g; own += x.get("amount") or 0
    if S is None: print(k, "not struck"); continue
    a, b = first[S], last[S]; o = max([min(last[g], b) for g in first if g != S and first[g] < b and last[g] > a and last[g] - first[g] > 5], default=a)
    print(f"{k} struck {a:.0f} last other dead {o:.0f} dead {b:.0f} ({b - a:.0f} s, alone {b - o:.0f} s) health {own / 1e6:.1f}M party {sum(v for t, v in d.items() if a <= t <= b) / 1e6 / (b - a):.2f}M/s")
