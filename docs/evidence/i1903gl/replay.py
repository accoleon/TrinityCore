"""replay.py [DRAWS]: the recorded keys of the wave played again with changed hits. Each member's health is the recorded one plus the difference the changed hits make (play); a hit moved
to another member takes health lost + absorbed + overkill there, no shield of the new victim counted. Nothing else reacts: no member presses or heals differently.
Rules: record = as recorded; ground = one Rotten Ground at a time on a member; +delay = also a tick on the throw's own victim comes 1 s later; picks-old = Rotten Supplies drawn again with ours' own fitted
weights (2.0 on the last 15 s' victims); picks-new = with the logs' (0.13, own previous victim 2.0); server = ground + delay + picks-new;
server-old = ground + delay + picks-old, the like for like of server.
A first death = the four others alive, nobody dead in the 30 s before (as i1903gk). saved = it does not happen up to its recorded second. new = a member dies in the replay with the four others alive in the record."""
import json, random, sys
from common import *
DRAWS = int(sys.argv[1]) if len(sys.argv) > 1 and __name__ == "__main__" else 40
class Key:
    def __init__(s, n):
        s.n = n; r = s.r = ours(n); d = r.d; pg = {f"Player-1-{g:08X}": g for g in r.role}; s.mem = [g for g in r.role]; s.max = {}
        s.hits, s.heals, s.deaths, s.revived = [], collections.defaultdict(list), [], collections.defaultdict(list)
        for t, g, k, x, y, p in d["ev"]:
            if t > r.hoard: continue
            if k == "damage/taken" and g in r.role: s.hits.append([t, g, p["spell"], p["source_guid"], p["health_removed"], p["absorbed"], p["hp"], p["max_hp"], bool(p["killed"]), None, p["overkill"] or 0]); s.max[g] = p["max_hp"]
            elif k == "heal/done" and p.get("target_guid") in pg: s.heals[pg[p["target_guid"]]].append((t, p["effective"] or 0, p["overheal"] or 0, p["target_hp"], p["target_max_hp"]))
            elif k == "death/died" and t > 0: s.deaths.append((t, g))
            elif k == "death/revived": s.revived[g].append(t)
    def alive(s, g, t):
        a = [(x, 0) for x, q in s.deaths if q == g and x < t] + [(x, 1) for x in s.revived[g] if x < t]; return not a or max(a)[1] == 1
    def firsts(s): return [(t, g) for t, g in s.deaths if all(s.alive(q, t) for q in s.mem if q != g) and not any(t - 30 < u < t for u, q in s.deaths)]
def redraw(k, rnd, own, rec):
    "Rotten Supplies drawn again: {(second, Gatherer): new victim}"
    prev, last, out = {}, {}, {}; tank = k.r.tank
    for h in k.hits:
        if h[2] != RS or h[1] == tank: continue
        c = [g for g in k.mem if g != tank and k.alive(g, h[0])] or [h[1]]
        w = [(own if prev.get(h[3]) == g else 1) * (rec if min([h[0] - t for (m, v), t in last.items() if v == g and m != h[3]], default=99) < 15 else 1) for g in c]
        v = rnd.choices(c, w)[0]; prev[h[3]] = v; last[h[3], v] = h[0]; out[h[0], h[3], h[1]] = v
    return out
def hitlist(k, rule, rnd):
    H = [h[:9] + [h, h[10]] for h in k.hits]
    if rule in ("picks-old", "picks-new", "server-old", "server"):
        d = redraw(k, rnd, *((1, 1.8) if rule.endswith("-old") else (2, .13))); throws = [(h[0], h[3], h[1]) for h in H if h[2] == RS]
        for h in H:
            if h[2] == RS: h[1] = d.get((h[0], h[3], h[1]), h[1])
            elif h[2] == GROUND:
                th = [x for x in throws if x[1] == h[3] and h[0] - 21 < x[0] < h[0]]
                if th and th[-1][2] == h[1]: h[1] = d.get(th[-1], h[1])
    if rule in ("+delay", "server", "server-old"):
        T = [(h[0], h[3], h[1]) for h in H if h[2] == RS]
        for h in H:
            if h[2] == GROUND and any(x[1] == h[3] and x[2] == h[1] and h[0] - 2.2 < x[0] < h[0] for x in T): h[0] += 1.0
    H.sort(key=lambda h: h[0])
    if rule in ("ground", "+delay", "server", "server-old"):
        last, out = {}, []
        for h in H:
            if h[2] == GROUND:
                if h[0] - last.get(h[1], -9) < .9: continue
                last[h[1]] = h[0]
            out.append(h)
        H = out
    return H
def play(k, H):
    """deaths of the replay: [(t, member)]. d = the replay's health less the recorded health: a removed hit adds to it, an added one takes from it, recorded overhealing fills a shortfall,
    a surplus is cut at maximum health. d = 0 without a change, so the record replays as it was."""
    out = []; new, old = collections.defaultdict(list), collections.defaultdict(list); [new[h[1]].append(h) for h in H]; [old[h[1]].append(h) for h in k.hits]
    for g in k.mem:
        kept = {id(h[9]) for h in new[g] if h[9][1] == g and h[9][0] == h[0]}
        ev = [(h[0], 0, h, id(h) in kept) for h in old[g]] + [(h[0], 1, h, 0) for h in new[g] if id(h[9]) not in kept] + [(x[0], 2, x, 0) for x in k.heals[g]]; ev.sort(key=lambda e: e[:2])
        up = sorted(k.revived[g]); d, rec, mx, dead = 0, None, k.max.get(g, 1), False
        for t, w, x, keep in ev:
            while up and up[0] <= t: up.pop(0); d, dead = 0, False; rec = None
            if t < 0 or dead: continue
            if w == 0:
                rec, mx = x[6], x[7]
                if not keep: d += x[4]
                if x[8]:   # the recorded death
                    dead = True; late = sum(n[4] + n[5] + n[10] for n in new[g] if id(n[9]) not in kept and t <= n[0] <= t + 1.05)   # what replaces it, or was put off by up to 1 s
                    if keep and d <= x[10] + late or not keep and d <= late: out.append((t, g))
                    continue
            elif w == 1: d -= x[4] + x[5] + x[10]
            else:
                rec, mx = x[3], x[4] or mx
                if d < 0: d += min(-d, x[2])
            if rec is None: rec = mx
            d = min(d, mx - rec)
            if d < 0 and rec + d <= 0: dead = True; out.append((t, g))
    return sorted(out)
def judge(k, H):
    P = play(k, H); f = k.firsts(); saved = {(t, g) for t, g in f if not any(q == g and t - 25 < u < t + .5 for u, q in P)}
    new = [(t, g) for t, g in P if all(k.alive(q, t) for q in k.mem) and not any(q == g and abs(u - t) < 25 for u, q in k.deaths) and not any(t - 30 < u < t for u, q in k.deaths)]
    return f, saved, new
if __name__ == "__main__":
    K = [Key(n) for n in P20 + P24]; res = {}
    for rule in ("record", "ground", "+delay", "picks-old", "picks-new", "server-old", "server"):
        n = 1 if rule in ("record", "ground", "+delay") else DRAWS; sv, nw, per = collections.Counter(), 0, collections.Counter(); F = []
        for k in K:
            for i in range(n):
                f, s, new = judge(k, hitlist(k, rule, random.Random(i))); nw += len(new) / n; per.update({(k.n, round(t)): 1 / n for t, g in s})
            F += [(k.n, round(t)) for t, g in f]
        res[rule] = per; print(f"{rule:10s} first deaths {len(F)}, saved {sum(per.values()):5.1f}, new {nw:.1f}")
    print("chance to be saved, by death:"); [print("  ", n, t, " ".join(f"{r} {res[r][n, t]:.2f}" for r in res)) for n, t in F]
