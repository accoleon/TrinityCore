"""i1903fj's table of our healing (k/s on one member by its own missing health; second row the 4 s before a bellow) without Strike for the Heart 458724,
which the recorded pulls healed at every attack of the Feral.   usage: ours_table.py ours.pkl     (../i1903fj/ours_healing.py writes it)"""
import pickle, sys
import numpy as np
ED = np.array((.05, .15, .30, .45, .60)); out = {}
for drop in (0, 458724):
    S = np.zeros((2, 6)); C = np.zeros((2, 6)); M = np.zeros((4, 6)); N = np.zeros((4, 6))
    for _, z in pickle.load(open(sys.argv[1], "rb")):
        raw = z["raw"].copy(); k = np.digitize(1 - z["hp"], ED); T = np.arange(z["N"]) / 10; ph = np.zeros(z["N"], int)
        for t, m, spell, amount, *_ in z["heals"]:
            if spell == drop: raw[int(round(t * 10)), m] -= amount
        for b in z["bel"]: ph[(T >= b - 4) & (T < b)] = 1
        for q in (0, 1):
            for b in range(6): w = (k == b) & (ph[:, None] == q); S[q, b] += raw[w].sum(); C[q, b] += w.sum()
        for m in range(4):
            for b in range(6): w = k[:, m] == b; M[m, b] += raw[w, m].sum(); N[m, b] += w.sum()
    print("without 458724" if drop else "as recorded"); print((S / np.maximum(C, 1) * 10 / 1e3).round(), "\n", (C / 10).round())
    for m, a in enumerate(("Restoration", "Feral", "Arms", "Outlaw")): print("  ", a, (M[m] / np.maximum(N[m], 1) * 10 / 1e3).round())
