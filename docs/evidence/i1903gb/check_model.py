"""tank.py against the three logged +24 Brewmasters at the three bosses: their logged hits, heals and casts, and the lowest health the log and the model give; then our build's
rules on the same hits with the logged heals. Every hit counts, the carried packs' too. usage: PYTHONPATH=/tmp/i1903fd python3 check_model.py"""
from norm import *
import tank as T
from tank import Tank, rules
NAMES = {119582: T.PB, 1241059: T.CI, 115399: T.BOB, 115203: T.FB, 132578: T.NIU}
BOSSES = {"Hoardmonger": "The Hoardmonger", "Sentinel": "Sentinel of Winter", "Nalorakk": "Nalorakk"}
def windows(r):
    out = {}
    for k, b in BOSSES.items():
        ts = [h["t"] for h in r["hits"] if h["src"] == b]
        if ts: out[k] = (min(ts) - 3, max(ts) + 1)
    return out
def replay(r, lo, hi, casts="log", scale=1.0, plan=None, drop=(), extra=0.0):
    hits = [(h["t"] - lo, h["net"], h["sp"] == 0 or h["stag"] / max(1, h["net"]) > .55, h["src"] + (" swing" if not h["sp"] else f" {h['sp']}"), h["oabs"]) for h in r["hits"] if lo <= h["t"] <= hi and h["net"] > 0 and h["src"] not in drop]
    heals = [(x[0] - lo, x[3]) for x in r["heals"] if lo <= x[0] <= hi and x[2] not in (216521, 383701)]
    cs = [(t - lo, NAMES[s]) for t, s in r["casts"] if lo <= t <= hi and s in NAMES]
    mx = sorted(h["mx"] for h in r["hits"] if h["mx"] and not h["fb"]); k = Tank(mx[len(mx) // 2], own=[0.0] * 6, others=[0.0, 0.0] + [extra] * 4, heal=scale); i = j = c = 0; t = 0.0
    first = next((h["hp"] / h["mx"] for h in r["hits"] if h["t"] >= lo and h["hp"]), 1); k.hp *= min(1, first)
    while t < hi - lo and not k.dead:
        t = round(t + .1, 1); now = []
        while i < len(hits) and hits[i][0] <= t: now.append(hits[i][1:]); i += 1
        while j < len(heals) and heals[j][0] <= t: k.gain(heals[j][1] * scale); j += 1
        due = []
        while c < len(cs) and cs[c][0] <= t: due.append(cs[c][1]); c += 1
        k.step(t, now, (lambda s: due) if casts == "log" else plan or rules)
    return k
if __name__ == "__main__":
    for code, name in REFS:
        r = ref(code)
        for b, (lo, hi) in windows(r).items():
            real = min([h["hp"] / h["mx"] for h in r["hits"] if lo <= h["t"] <= hi and h["hp"]] + [x[2] / x[3] for x in r["ticks"] if lo <= x[0] <= hi and x[2]])
            a = replay(r, lo, hi); d = replay(r, lo, hi, "rules"); print(f"{name} {b:12} {hi - lo:4.0f} s: logged lowest {real:.0%}; model with the logged casts {'dies ' + str(a.dead) if a.dead else 'lives'}, lowest {a.low:.0%}; our rules {'dies ' + str(d.dead) if d.dead else 'lives'}, lowest {d.low:.0%}")
