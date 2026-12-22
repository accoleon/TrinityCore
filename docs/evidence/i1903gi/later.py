"""later.py: every `decide` row before The Hoardmonger's pull, asked again with one creature's spike (run i1903gf's fix): the largest prefix of the offered route pulls the projection lets live.
Offered: the row's route pulls ceiling; the candidate's walk and draw as BotGatherCapacity::Choose counts them."""
import collections, math, re, sys, beside as B, state as S
from castlib import P
def packs(q, t, nums):
    out = []; f = {q.cr[u]["spawn"] for u in q.fighting(t)}
    for n in nums:
        l = [s for s in S.ROUTE.get(n, []) if q.killed.get(s, 1e9) > t and s not in f]; g = []
        while l:
            pk = [l.pop(0)]
            for a in pk:
                for s in list(l):
                    if math.dist(S.SP[a][1:], S.SP[s][1:]) <= 10: pk.append(s); l.remove(s)
            g.append(pk)
        pos = q.where(q.p["tank"], t); g.sort(key=lambda p: min(math.dist(pos, S.SP[s][1:]) for s in p)); out += [(n, p) for p in g]
    return out
def live(q, t, units, full=False, heal=1.0, m=None):
    B.rows(q, t, False); m = m or B.model(q, t); tg = []; walked = 0; last = None
    for n, p in units:
        if last: walked += math.dist(S.SP[last][1:], S.SP[p[0]][1:])
        last = p[0]; tg += [(P.HP[S.SP[s][0]], S.SP[s][0], walked / 8) for s in p]
    mem = sorted(q.p["members"], key=lambda g: g != q.p["tank"]); mx = [B.MAXHP[q.p["members"][g][:4]] for g in mem]
    body = [(i == 0, x, x, m["rt"] if i == 0 else m["ro"] / 4, m["ot"] if i == 0 else m["oo"]) for i, x in enumerate(mx)]
    r = P.project("cast", tg, body, max(m["draw"], walked / 8 + 4), m["d1"], m["a"], False, 1.0, .5, m["heal"] * heal); B._set[0] = None
    return r
if __name__ == "__main__":
    for lvl in (20, 24):
        print(f"\n+{lvl}: party, s | chosen of offered, reason | with one creature's spike: largest that lives, what stops the next")
        for n, q in B.PARTIES.items():
            if q.p["level"] != lvl: continue
            for t, z, d in q.dec:
                if t > q.end: break
                nums = [int(x.split(".")[0]) for x in d["route_pulls"].split(",")]; ch = range(1, 9) if d["chain"] == 12 else range(10, 13) if d["chain"] == 21 else sorted(set(nums))
                u = packs(q, t, [k for k in ch if k in S.ROUTE]); best = 0; why = "all"
                for k in range(1, len(u) + 1):
                    r = live(q, t, u[:k])
                    if r[0] is not None and r[1] is None: best = k
                    else: why = f"with {sum(len(p) for _, p in u[:k])} {'tank' if r[2] == 0 else 'dealer/healer'} ends at {r[1] if r[1] is not None else 0:.0f} s ({'+'.join(str(a) for a, _ in u[:k])})"; break
                print(f"{n} {t:5.0f} chain {d['chain']} | {d['chosen']} of {d['ceiling']} {d['reason']:8s} {d['candidates'].split(' ')[0]:16s}| {sum(len(p) for _, p in u[:best])} of {sum(len(p) for _, p in u)}; {why}")
