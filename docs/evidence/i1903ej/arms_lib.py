"""Readers shared by the i1903ej scripts: the Arms casts and damage of the cached Warcraft Logs fights and of our bots-events
archives, in one shape. Times are seconds; a cast is (t, name, spell, extra), a damage row (t, name, spell, amount, target, crit)."""
import importlib.machinery, importlib.util, os, sys
from collections import defaultdict
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
_l = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", _l)); sys.modules["mpc"] = mpc
_l.exec_module(mpc)
REFS = {"26582959": "+24", "g1yVTahJpmx7ndZk#33": "+25", "8AfJQyt2FxjqMhZD#1": "+23", "KdxzMVGT7PgJZ4LW#4": "+22", "VqtQ1w4mBkYLD68A#29": "+21"}
NAME = {100: "Charge", 845: "Cleave", 1464: "Slam", 1269383: "Heroic Strike", 7384: "Overpower", 12294: "Mortal Strike", 281000: "Execute",
        163201: "Execute", 260798: "Execute", 5308: "Execute", 167105: "Colossus Smash", 107574: "Avatar", 446035: "Bladestorm",
        227847: "Bladestorm", 50622: "Bladestorm", 260708: "Sweeping Strikes", 446005: "Reap the Storm", 445579: "Slayer's Strike",
        315961: "Dreadnaught", 262115: "Deep Wounds", 388539: "Rend", 1300660: "Concussive Slam", 1306624: "Perfected Guillotine",
        1: "melee", 0: "melee", 202168: "Impending Victory"}
GCD = {"Cleave", "Slam", "Heroic Strike", "Overpower", "Mortal Strike", "Execute", "Colossus Smash", "Bladestorm", "Impending Victory"}
SOURCE = {"Execute": ("Execute",), "Cleave": ("Cleave",), "Overpower": ("Overpower", "Dreadnaught"), "Mortal Strike": ("Mortal Strike",),
          "Heroic Strike": ("Heroic Strike",), "Slam": ("Slam",), "Bladestorm": ("Bladestorm",), "Colossus Smash": ("Colossus Smash",)}
BANDS = ((1, 1), (2, 3), (4, 6), (7, 99))


class Side:
    def __init__(self, label, casts, dmg):
        self.label, self.casts, self.dmg = label, casts, dmg


def ref_side(sel):
    cache = mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")
    r = mpc.resolve_ref(sel, cache)
    me = next(a for a, p in r.players().items() if p["spec"] == "Warrior-Arms")
    casts = []
    for e in r.events("Casts", "Friendlies"):
        if e.get("sourceID") != me or e["type"] != "cast" or e["abilityGameID"] not in NAME:
            continue
        cr = (e.get("classResources") or [{}])[0]
        if e["abilityGameID"] == 12294 and not cr.get("cost"):
            continue                    # Unhinged's own Mortal Strikes
        casts.append((r.fs(e["timestamp"]), NAME[e["abilityGameID"]], e["abilityGameID"],
                      {"rage": cr.get("amount"), "cost": cr.get("cost") or 0, "target": f'{e.get("targetID")}.{e.get("targetInstance", 0)}', "ev": e}))
    dmg = []
    fr = set(r.players()) | set(r.owner())
    for e in r.events("DamageDone", "Friendlies"):
        if e.get("sourceID") == me and e["type"] == "damage" and e.get("targetID") not in fr:
            dmg.append((r.fs(e["timestamp"]), NAME.get(e["abilityGameID"], str(e["abilityGameID"])), e["abilityGameID"], e["amount"] + e.get("absorbed", 0),
                        f'{e["targetID"]}.{e.get("targetInstance", 0)}', e.get("hitType") == 2, e))
    s = Side(sel, casts, dmg)
    s.ref = r
    return s


def our_sides(spec, runs=None, open_end=False):
    """One Side per Arms bot of the archive's parties, over mplus-compare's run window (key start to the first wipe).
    A rotation row is written when the cast is verified, `read_ms` after the cast: the cast's own time is used."""
    ours = mpc.Ours(spec)
    win = mpc.Windows("run", 3.0, 29.0, None, None, None, None, 8)
    out = []
    for P in ours.parties(24, None):
        w = win.ours(P, open_end)
        if not w or w.hi <= w.lo:
            continue
        for g, m in P.members.items():
            if m["spec"] != "Warrior-Arms":
                continue
            cs = [((c[0] - (c[3].get("read_ms") or 0)) / 1000, NAME[c[1]], c[1], {"rage": c[3].get("power_before"), "cost": None, "d": c[3]})
                  for c in mpc.dedupe_casts(mpc.our_casts(P, g, w.lo, w.hi, mpc.ALL_SOURCES)) if c[1] in NAME]
            ds = [(t / 1000, NAME.get(d.get("spell") or 0, str(d.get("spell"))), d.get("spell") or 0, d.get("amount") or 0, d.get("target_guid", ""), d.get("crit"), d)
                  for t, _, d in P.db.rows([g], "damage", "done", w.lo, w.hi, P.run) if d.get("target_entry")]
            if ds:
                s = Side(P.label, cs, ds)
                s.P, s.g = P, g
                out.append(s)
    return out


def target_counts(dmg):
    """{second: distinct creatures damaged in the 4 s around it}."""
    b = defaultdict(set)
    for d in dmg:
        b[int(d[0])].add(d[4])
    return {s: len(set().union(*(b.get(s + k, ()) for k in range(-2, 2)))) for s in range(int(min(b)), int(max(b)) + 1)} if b else {}


def bladestorms(S):
    """[(first strike, last strike)] of each Bladestorm cast."""
    out = []
    strikes = [d[0] for d in S.dmg if d[1] == "Bladestorm"]
    for t, name, _, _ in S.casts:
        if name == "Bladestorm":
            ts = [u for u in strikes if t - .4 <= u <= t + 7.5]
            if ts:
                out.append((ts[0], ts[-1]))
    return out


def outside_bladestorm(S):
    """The side without the filler casts inside a Bladestorm (the core refuses them), its Bladestorm seconds in `S.busy`."""
    w = bladestorms(S)
    S.casts = [c for c in S.casts if c[1] not in GCD or c[1] == "Bladestorm" or not any(a + .1 < c[0] < b - .1 for a, b in w)]
    S.busy = {s for a, b in w for s in range(int(a) + 1, int(b) + 1)}
    return S


def band(n):
    return next((i for i, (lo, hi) in enumerate(BANDS) if lo <= n <= hi), None)
