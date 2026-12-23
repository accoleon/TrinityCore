"""packed.py S.pkl PKLDIR_PO PKLDIR_NO: of the trash seconds with eight or more alive, the share inside each major cooldown's window, and the seconds from a pack reaching eight to the first cast.
Our Heroism comes from the `rotation.lust_order` rows (the order's cast writes no cast_verified row)."""
import sys, pickle, statistics as st; import lib
S = lib.load(sys.argv[1]); G = lib.groups(S); D = {"po": sys.argv[2], "no": sys.argv[3]}; print("columns:", list(G))
for k, x in S.items():
    if k[:2] in D:
        P = pickle.load(open(f"{D[k[:2]]}/{k[2:]}.pkl", "rb")); x.lust = [e[0] for e in P["ev"] if (e[2], e[3]) == ("rotation", "lust_order") and e[4].get("what") != "refused"]
    else: x.lust = [t for t, s in x.s["c"]["Elemental"] if s in (32182, 2825)]
M = [("Arms", (107574,), "Avatar", 20), ("Arms", (227847, 446035), "Bladestorm", 5), ("Arms", (167105,), "Colossus Smash", 10), ("Elemental", (114050, 1219480), "Ascendance", 18), ("Elemental", (443454,), "Ancestral Swiftness", 10), ("Elemental", (192222, 462620, 61882), "Earthquake", 6), ("Subtlety", (121471,), "Shadow Blades", 16),
     ("Subtlety", (185313,), "Shadow Dance", 8), ("Subtlety", (280719,), "Secret Technique", 10), ("Blood", (49028,), "Dancing Rune Weapon", 8), ("Holy", (31884,), "Avenging Wrath", 20), ("Elemental", None, "Heroism", 40)]
for sp, ids, nm, dur in M:
    o = []
    for g, ss in G.items():
        big = cov = n = 0; first = []
        for x in ss:
            c = x.lust if ids is None else [t for t, s in x.s["c"][sp] if s in ids]; ok = [i for i in range(x.n) if len(x.alive[i]) >= 8 and not x.inboss[i]]; w = {int(t) + j for t in c for j in range(dur)}
            big += len(ok); cov += len(w & set(ok)); n += sum(1 for t in c if int(t) in set(ok))
            for a, b in lib.spans(ok, 3):
                if b - a >= 15: first.append(next((t - a for t in sorted(c) if a - 5 <= t <= b), 99))
        o.append(f"{100 * cov / max(1, big):3.0f}% ({st.median(first) if first else 0:4.1f} s)")
    print(f"{sp:9} {nm:20} {dur:2} s | " + " | ".join(o))
