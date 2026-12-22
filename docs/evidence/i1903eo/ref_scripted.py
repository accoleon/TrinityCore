"""Scripted waits of the last wing in the logged runs (Warcraft Logs cache): how long a party that is there waits.

usage: uv run --with click python3 ref_scripted.py [RUN...]     default: every stored Den of Nalorakk run

arrive = the first second any member's logged position is within 30 yd of Zul'jarra's arena spawn (4957.3, -4844.6);
nanea = the first event with Loa Speaker Nanea on either side; end = her last damage taken (her Death event beside it);
pull = the first event with Nalorakk; pyre = Sentinel of Winter's death to the first member's position in the hub (y > -4950)."""
import importlib.machinery, importlib.util, math, os, sys, glob
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
L = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
runs = sys.argv[1:] or [os.path.basename(p)[:-5] for p in sorted(glob.glob(f"{ROOT}/docs/reference/mplus/den-of-nalorakk/*.json"))]
print("run key | sentinel dies | hub +s | trial spot +s | nanea first +s after arrival | nanea dmg end | her fight s | nalorakk first + s after end | first hit on him")
for r in runs:
    try: f = mpc.resolve_ref(r, cache); pl = f.players(); actors, ab = f.master()
    except Exception as e: print(r, "skipped", e); continue
    P = f.record["pulls"]
    if len(P) < 3: print(r, "has", len(P), "boss pulls"); continue
    s_end = P[1]["fight_end_s"]
    npc = lambda i: actors.get(i, {}).get("gameID")
    pos = f.positions()
    tr = sorted((x[0], x[2], -x[1]) for k in pl for x in pos.get(f"{k}.0", []) if x[0] > s_end)
    hub = next((t for t, x, y in tr if y > -4950), None)
    arr = next((t for t, x, y in tr if math.hypot(x - 4957.34, y + 4844.57) <= 30 and x > 4900), None)
    na, nb, hit, cast = [], [], [], []
    for d, h in (("DamageDone", "Friendlies"), ("DamageTaken", "Friendlies"), ("Casts", "Enemies")):
        for e in f.events(d, h, s_end, None, check=False):
            for side in ("sourceID", "targetID"):
                n = npc(e.get(side))
                if n == 244889:
                    na.append(f.fs(e["timestamp"]))
                    if d == "DamageDone": nb.append(f.fs(e["timestamp"]))
                if n == 246404:
                    cast.append(f.fs(e["timestamp"]))
                    if d == "DamageDone": hit.append(f.fs(e["timestamp"]))
    if not na or not nb: print(r, "no Nanea"); continue
    n0, ne = min(na), max(nb); post = [t for t in cast if t > ne + 5]; ph = [t for t in hit if t > ne + 5]
    D = [f.fs(e["timestamp"]) for e in f.events("Deaths", "Enemies", s_end, None, check=False) if npc(e.get("targetID")) == 244889]
    g = lambda v: "-" if v is None else f"{v:.1f}"
    print(f"{r} +{f.record['mythic_level']} | {s_end:.1f} | {g(hub and hub - s_end)} | {g(arr and arr - s_end)} | {g(arr and n0 - arr)} | {ne:.1f} (death {[round(x, 1) for x in D]}) | {ne - n0:.1f} | {g(min(post) - ne if post else None)} | {g(min(ph) - ne if ph else None)}")
