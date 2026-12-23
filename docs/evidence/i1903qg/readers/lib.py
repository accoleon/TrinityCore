"""lib.py: one-second state of a side of load.py's pickle. A second is trash when no boss is engaged; in combat when a creature is alive and engaged (first blow in either direction to its death, a creature that never dies
to its last blow) and a member dealt or took damage within 5 s."""
import pickle, bisect, collections as C
DEALERS = ("Arms", "Elemental", "Subtlety"); SPECS = ("Blood", "Holy") + DEALERS; BOSS = (241812, 244100, 246404)
def pulls(s, gap=20):
    """boss windows: every stretch of blows on a boss, gaps up to `gap` s closed"""
    out = []
    for b in BOSS:
        cur = None
        for t in sorted(x[0] for x in s["d"] if x[6] == b):
            if cur and t - cur[1] <= gap: cur[1] = t
            else: cur = [t, t]; out.append(cur)
    return sorted(out)
def spans(ts, gap=5):
    out = []
    for t in sorted(ts):
        if out and t - out[-1][1] <= gap: out[-1][1] = t
        else: out.append([t, t])
    return out
class Side:
    """life: a creature is in the fight from its first blow taken to its death or last blow, in stretches when nothing passes between it and the party for over 20 s (a wipe, a walk home). The Winter Squall's
    Harsh Winds strike the party from afar all through its stretch: no blow of 250478 counts before the party has struck it."""
    def __init__(self, s):
        self.s = s; self.boss = pulls(s); self.n = int(s["end"]) + 2; self.kill = {}; self.ent = {}; ts = C.defaultdict(list)
        for x in s["d"]:
            ts[x[5]].append(x[0]); self.ent[x[5]] = x[6]
            if x[7]: self.kill[x[5]] = x[0]
        first = {g: min(v) for g, v in ts.items()}; hits = []
        for t, g, _ in s["k"]:
            if g in first and t >= first[g] - (0 if self.ent[g] == 250478 else 5) and t <= self.kill.get(g, 1e9): ts[g].append(t); hits.append(t)
        self.spans = {g: spans([t for t in v if t <= self.kill.get(g, 1e9)], 20) for g, v in ts.items()}
        self.life = {g: (v[0][0], v[-1][1]) for g, v in self.spans.items()}
        F = [False] * (self.n + 1)
        for a, b in spans([x[0] for x in s["d"]] + hits):
            for i in range(int(a), int(b) + 1): 
                if i < self.n: F[i] = True
        B = [False] * (self.n + 1)
        for a, b in self.boss:
            for i in range(max(0, int(a)), min(self.n, int(b) + 1)): B[i] = True
        self.fight = F; self.inboss = B; self.trash = [i for i in range(self.n) if F[i] and not B[i]]
        al = C.defaultdict(set)
        for g, v in self.spans.items():
            for a, b in v:
                for i in range(int(a), min(self.n, int(b) + 1)): al[i].add(g)
        self.alive = al; self.dmg = C.defaultdict(C.Counter); self.hit = C.defaultdict(lambda: C.defaultdict(set))
        for x in s["d"]: self.dmg[x[1]][int(x[0])] += x[3]; self.hit[x[1]][int(x[0])].add(x[5])
def load(p): return {k: Side(v) for k, v in pickle.load(open(p, "rb")).items()}
def groups(S): return {"log +24": [S["26968381"]], "log +21": [S["22980036"]], "po +20": [S[k] for k in sorted(S) if k[:3] == "poa"], "no +20": [S[k] for k in sorted(S) if k[:3] == "noa"], "po +24": [S[k] for k in sorted(S) if k[:3] == "pob"], "no +24": [S[k] for k in sorted(S) if k[:3] == "nob"]}
