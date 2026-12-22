"""One member's raw healing at each 0.1 s by its own missing health, by whether it is the most hurt of the four, and by the 4 s before a bellow.
usage: heal_model.py ref.npz|ours.pkl      (ref_npz.py and ours_healing.py write them)"""
import pickle, sys
import numpy as np
ED = np.array((.05, .15, .30, .45, .60)); BEL = [9.5, 51.7, 96.5, 136.7, 176.8, 216.8]
def load(p):
    if p.endswith("npz"): z = np.load(p); return [dict(hp=z["hp"], raw=z["raw"], bel=BEL)]
    return [z for _, z in pickle.load(open(p, "rb"))]
def tables(P):
    """[(4 s before a bellow, else)][(another is more hurt, the most hurt)][bucket] k/s, and the member-seconds"""
    S = np.zeros((2, 2, 6)); C = np.zeros((2, 2, 6))
    for z in P:
        hp, raw = z["hp"], z["raw"]; T = np.arange(len(hp)) / 10; ph = np.zeros(len(hp), int)
        for b in z["bel"]: ph[(T >= b - 4) & (T < b)] = 1
        k = np.digitize(1 - hp, ED); low = (hp <= hp.min(1, keepdims=True) + 1e-9) & (hp < .95)
        for p in (0, 1):
            for l in (0, 1):
                for b in range(6): q = (k == b) & (low == l) & (ph[:, None] == p); S[p, l, b] += raw[q].sum(); C[p, l, b] += q.sum()
    return S / np.maximum(C, 1) * 10 / 1e3, C / 10
if __name__ == "__main__":
    for f in sys.argv[1:]:
        t, c = tables(load(f)); print(f)
        for p, a in enumerate(("other times", "4 s before a bellow")):
            for l, b in enumerate(("another member more hurt", "the most hurt")): print(f"  {a:20} {b:25}", " ".join(f"{x:4.0f} ({y:.0f} s)" for x, y in zip(t[p, l], c[p, l])))
