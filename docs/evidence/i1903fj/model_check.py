"""The healing model against logged damage: the logged damage and maximum health of each kill's members other than the tank, REF healing with its swings, one
potion of 522k under 30%.  26582959 gave the healing table; the other kills are held out (their healing is not cached, so their healing cooldowns and
self heals are missing here).  usage: uv run --with numpy python model_check.py kills.json [N]"""
import json, sys
import numpy as np
import replay as R
TANK = ("Brewmaster", "Guardian", "Blood", "Protection", "Vengeance")
def one(kill, table, swing, n, seed=1):
    ids = {i: k for k, i in enumerate(i for i, s in kill["players"].items() if s.split("-")[-1] not in TANK)}; m = len(ids); N = int(kill["dur"] * 10)
    dm = np.zeros((N, m)); mx = np.full((N, m), np.nan); bel = []; over = 0
    for e in sorted(kill["taken"], key=lambda e: e["t"]):
        k = ids.get(str(e["targetID"]))
        if k is None or not 0 <= e["t"] < kill["dur"] - .1: continue
        s = int(e["t"] * 10); dm[s, k] += e.get("amount") or 0; over += (e.get("overkill") or 0) > 0
        if e.get("maxHitPoints"): mx[s, k] = e["maxHitPoints"]
        if "ellow" in kill["abilities"].get(str(e["abilityGameID"]), "") and (e.get("unmitigatedAmount") or 0) > 5 * 1e5 and (not bel or e["t"] - bel[-1] > 5): bel.append(e["t"])
    for k in range(m):
        w = np.where(~np.isnan(mx[:, k]))[0]; mx[:, k] = mx[w[np.clip(np.searchsorted(w, np.arange(N), side="right") - 1, 0, len(w) - 1)], k]
    rng = np.random.default_rng(seed); hp = np.tile(mx[0], (n, 1)); dead = np.zeros((n, m), bool); potion = np.ones((n, m), bool); T = np.arange(N) / 10
    pre = np.zeros(N, int)
    for b in bel: pre[(T >= b - 4) & (T < b)] = 1
    for s in range(N):
        if s: hp *= mx[s] / mx[s - 1]
        hp -= dm[s]; dead |= hp <= 0
        d = ~dead & potion & (hp < .3 * mx[s]); hp += d * 522e3; potion &= ~d
        if s % 20 == 0: draw = (rng.random((n, m)) * 1000).astype(int)
        k = np.digitize(1 - hp / mx[s], R.EDGE); hp = np.where(dead, 0, np.minimum(hp + np.array(table)[pre[s]][k] * 100 * (R.QUANT[k, draw] if swing else 1), mx[s]))
    return dead.any(1).mean(), dict(zip([kill["players"][i].split("-")[-1] for i in ids], (1000 * dead.mean(0)).round().astype(int).tolist())), over, len(bel)
if __name__ == "__main__":
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 1000
    for kill in sorted(json.load(open(sys.argv[1])), key=lambda k: -k["level"]):
        if kill["level"] < 17: continue
        a, who, over, b = one(kill, R.REF, True, n); print(f"{kill['run']} +{kill['level']} {kill['dur']:.0f} s, {b} bellows, logged hits with overkill {over}: lost {1000 * a:.0f} of 1000 with the swings, {1000 * one(kill, R.REF, False, 1)[0]:.0f} without; {who}")
