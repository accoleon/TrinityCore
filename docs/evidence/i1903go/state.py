"""state.py: the state `BotPrepOrders::UpdateLeftover` read, rebuilt once a second from a recorded party (load.py's pickle), and which of its conditions were false.
A creature fights from its first damage to its death or its last damage; its victim is the member of its last melee hit within 6 s (none: it attacks nobody, as an Effigy).
Mana is what the healer's last cast found; health the last hit or projection row; a raid buff counts as missing for 3 s after a revival (no row names it)."""
import bisect, collections, math, pickle, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; DT = Path("/home/accoleon/wowmidnight/stacks/active/i1903go/tree/docs/evidence/i1903dt")
BOSS, EFFIGY = 241812, 245567
SUMMONS = {245567, 246591, 244759, 248666, 272074}
SP = {}
for l in (HERE / "spawns.tsv").read_text().splitlines()[1:]:
    a = l.split("\t"); SP[int(a[0])] = (int(a[1]), float(a[2]), float(a[3]))
ROUTE = collections.defaultdict(list)
for l in (DT / "route.tsv").read_text().splitlines()[1:]:
    a = l.split("\t")
    if a[0] == "2825": ROUTE[int(a[2])].append(int(a[4]))
OF = {s: n for n, l in ROUTE.items() for s in l}
CARRIED = {13, 14}          # into The Hoardmonger from +20


def at(rows, t, key=0):
    """The last row at or before t."""
    i = bisect.bisect_right(rows, (t, math.inf)) - 1 if rows and isinstance(rows[0], tuple) and len(rows[0]) == 2 else bisect.bisect_right([r[0] for r in rows], t) - 1
    return rows[i] if i >= 0 else None


class Party:
    def __init__(self, p):
        self.p = p; self.end = p["boss"] or p["end"]; self.cr = {}
        for u, (e, spawn, a, z, dead, dm) in p["dmg"].items():
            if e == BOSS or not e: continue
            self.cr[u] = dict(entry=e, spawn=spawn, a=a, z=dead or z, dead=dead, dm=[(s, x) for s, x, *_ in dm], total=sum(x for _, x, *_ in dm))
        self.melee = collections.defaultdict(list)
        for s, g, u, m, *_ in p["hits"]:
            self.melee[u].append((s, g))
        self.killed = {c["spawn"]: c["dead"] for c in self.cr.values() if c["spawn"] and c["dead"]}
        self.spans = {}
        down = sorted(p["deaths"]); up = sorted(p["revived"])
        self.dead = [(s, next((r[0] for r in up if r[1] == g and r[0] > s), 1e9), g) for s, g, *_ in down]
        self.pulls = [(s, d) for s, d in p["pull"] if d["result"] == "pulling"]; self.cleared = [(s, d) for s, d in p["pull"] if d["result"] == "cleared"]
        self.walks = []; o = None
        for s, d in p["walk_plan"]:
            if d["result"] == "planned": o = s
            elif o is not None: self.walks.append((o, s)); o = None
        if o is not None: self.walks.append((o, 1e9))
        self.left = []; o = None
        for s, d in p["leftover"]:
            if d["result"] in ("walk_on", "overlap"): o = s
            elif o is not None: self.left.append((o, s)); o = None
        self.rec = [(s, next((r[0] for r in p.get("recovery_resume", []) if r[0] > s), 1e9)) for s, _ in p.get("recovery_start", [])]
        self.dec = []
        for s, d in p["capacity"]:
            if d["result"] == "decide": self.dec.append([s, 1e9, d])
            elif d["result"] == "outcome" and self.dec: self.dec[-1][1] = s
        self.learn = [(s, d) for s, d in p["capacity"] if d["result"] == "learn"]

    def fighting(self, t, effigies=True):
        return [u for u, c in self.cr.items() if c["a"] <= t <= c["z"] and (c["dead"] is None or t < c["dead"]) and (effigies or c["entry"] not in SUMMONS)]

    def health(self, u, t, hpmax):
        c = self.cr[u]; done = sum(x for s, x in c["dm"] if s <= t)
        return max(1.0, c["total"] - done) if c["dead"] else max(1.0, hpmax - done)

    def member(self, g, t):
        r = at(self.p["hp"].get(g, []), t); return r[1] if r and t - r[0] < 20 else 1.0

    def where(self, g, t):
        r = at(self.p["pos"][g], t) or self.p["pos"][g][0]; return (r[1], r[2])

    def mana(self, t):
        r = at(self.p["mana"], t); return r[1] if r else 1.0

    def pending(self, t):
        out = []; f = {self.cr[u]["spawn"] for u in self.fighting(t)}
        for n in sorted(ROUTE):
            if n > 15: break
            l = [s for s in ROUTE[n] if self.killed.get(s, 1e9) > t and s not in f]
            if l: out.append((n, l))
        return out

    def state(self, t):
        """-> dict of the conditions that were false, with their values; '' keys of the first gate end the question."""
        F = self.fighting(t); r = collections.OrderedDict(); p = self.p
        pull = at([(s, i) for i, (s, _) in enumerate(self.pulls)], t); cl = at([(s, 0) for s, _ in self.cleared], t)
        if any(a <= t < b for a, b in self.rec): r["recovery"] = 1
        if pull is None or (cl and cl[0] >= pull[0]): r["no pack (cleared)"] = 1
        if any(a <= t < b for a, b in self.walks): r["gather or walk"] = 1
        if any(a <= t < b for a, b in self.left): r["walked on already"] = 1
        if r: return F, r
        d = [g for a, b, g in self.dead if a <= t < b]
        if d: r["a member is dead"] = len(d)
        since = t - pull[0]
        if since < 5: r["fought under 5 s"] = round(since, 1)
        if self.mana(t) < .95: r["healer's mana under 95%"] = round(self.mana(t), 2)
        if self.member(p["healer"], t) < .8 and p["healer"] not in d: r["healer's health under 80%"] = round(self.member(p["healer"], t), 2)
        if self.member(p["tank"], t) < .7: r["tank under 70%"] = round(self.member(p["tank"], t), 2)
        low = min([self.member(g, t) for g in p["members"] if g != p["tank"] and g not in d] or [1])
        if low < .6: r["a member under 60%"] = round(low, 2)
        eff = off = 0
        for u in F:
            m = [(s, g) for s, g in self.melee[u] if t - 6 <= s <= t]
            if self.cr[u]["entry"] == EFFIGY: eff += 1
            elif m and m[-1][1] != p["tank"] and all(g != p["tank"] for s, g in m if s >= t - 2.5): off += 1
        if eff: r["an Effigy lives"] = eff
        if off: r["a creature off the tank"] = off
        dec = self.dec and next((x for x in reversed(self.dec) if x[0] <= t < x[1]), None)
        if dec and dec[2]["forced"]: r["forced fight"] = 1
        have = {self.cr[u]["spawn"] for u in F}; pk = [int(x) for x in self.pulls[pull[1]][1].get("pack_spawns", "").split(",") if x]
        if dec and dec[0] >= pull[0] - 1:
            taken = {int(x.split(".")[0]) for x in dec[2]["route_pulls"].split(",")}; pk = [x for x in pk if OF.get(x) in taken]
        nf = [x for x in pk if x not in have and self.killed.get(x, 1e9) > t]
        if nf: r["a pack creature does not fight"] = nf
        if any(0 <= t - b < 3 for a, b, g in self.dead): r["a raid buff (revival)"] = 1
        return F, r


def parties(path="/tmp/gi/run1.pkl"):
    return {k: Party(v) for k, v in sorted(pickle.load(open(path, "rb")).items())}


if __name__ == "__main__":
    for lvl in (20, 24):
        C = collections.Counter(); O = collections.Counter(); T = collections.Counter(); per = {}
        for n, q in parties(*sys.argv[1:2]).items():
            if q.p["level"] != lvl: continue
            only = collections.Counter()
            for t in range(int(q.end)):
                F, r = q.state(t)
                if not F: T["nobody fights"] += 1; continue
                T["fight"] += 1; g = [k for k in r if k in ("recovery", "no pack (cleared)", "gather or walk", "walked on already")]
                if g: T["gate: " + g[0]] += 1; continue
                T["asked"] += 1
                for k in r: C[k] += 1
                if len(r) == 1: O[next(iter(r))] += 1; only[next(iter(r))] += 1
                if not r: T["none false"] += 1; only["none"] += 1
            per[n] = only
        print(f"\n+{lvl}, seconds of six parties before The Hoardmonger's pull:", dict(T)); print("condition false | s | the only one")
        for k, v in C.most_common(): print(f"{k} | {v} | {O[k]}")
        for n, o in per.items(): print(n, dict(o.most_common()))
