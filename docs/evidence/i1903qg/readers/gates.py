"""gates.py S.pkl PKLDIR_PO PKLDIR_NO: every gate/use and boon order of a dealer on trash with four or more alive: from issue to end, the seconds the member deals nothing in it, creatures alive, the damage lost (its own rate a creature-second at the
same number alive x those seconds), the state of the pull (seconds until the pack was dead) and the seconds from the use to the party's next first blow beyond the gate."""
import sys, pickle, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); D = {"po": sys.argv[2], "no": sys.argv[3]}; tot = C.defaultdict(C.Counter); rows = []
for k, x in S.items():
    if k[:2] not in D: continue
    P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); g = k[:2] + ("+20" if x.s["lv"] == 20 else "+24"); tot[g]["keys"] += 1; O = {}
    rate = {s: C.defaultdict(list) for s in lib.DEALERS}
    for s in lib.DEALERS:
        for i in x.trash: rate[s][min(20, len(x.alive[i]))].append(x.dmg[s][i])
    for e in P["ev"]:
        p = e[4]
        if (e[2], e[3]) == ("controller", "order") and p.get("kind") in ("gate", "boon") and P["mem"].get(e[1]) in lib.DEALERS:
            q = O.setdefault((p["kind"], p["order_id"]), [e[0], e[0], P["mem"][e[1]], p.get("reason") or p.get("step") or "", p.get("target_entry")]); q[1] = e[0]
    for (kind, _), (a, b, s, why, ent) in O.items():
        sec = [i for i in range(int(a), int(b) + 1) if i < x.n and x.fight[i] and not x.inboss[i] and len(x.alive[i]) >= 4]; z = [i for i in sec if not x.dmg[s][i]]
        if len(z) < 4: continue
        lost = sum(st.mean(rate[s][min(20, len(x.alive[i]))]) for i in z) / 1e6; tot[g][kind + " M"] += lost; tot[g][kind + " s"] += len(z); tot[g][kind + " n"] += 1
        end = next((i for i in range(int(b), x.n) if len(x.alive[i]) < 2), x.n); rows.append((lost, f"{k} {s} {kind} {ent} {a:.0f}-{b:.0f} without a hit {len(z)} s of {len(sec)}, alive {st.mean(len(x.alive[i]) for i in z):.1f}, lost {lost:.1f} M, pack dead {end - b:.0f} s after"))
for g, t in tot.items(): print(g, "a key:", {q: round(v / t["keys"], 1) for q, v in t.items() if q != "keys"})
for _, r in sorted(rows, reverse=True)[:40]: print(r)
