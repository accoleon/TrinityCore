"""later.py: this build's chance (its rows and reach) against the recorded first deaths, by first and later gather, creatures beside and lust; expected = the sum of the chances."""
from fit import *
if __name__ == "__main__":
    R = recs(as_now(states(), G)); c = (0.046, 0.05)
    for g in R: g["p"] = chance(g, c); d = g["f"]["d"]; g["seq"] = d["seq"]; g["b"] = d.get("beside") or 0; g["lust"] = bool(d["lust"]); g["n"] = len(met(g["f"]))
    def line(nm, S):
        if S: print(f"{nm:34s} {len(S):4d} gathers, expected {sum(g['p'] for g in S):5.1f}, with a death {sum(g['who'] is not None for g in S):3d} (tank first {sum(g['who'] == 't' for g in S)}) | chance under 25 %: {sum(g['p'] < .25 for g in S):3d}, expected {sum(g['p'] for g in S if g['p'] < .25):4.1f}, with a death {sum(g['who'] is not None for g in S if g['p'] < .25):3d}")
    for lv in (20, 24):
        W = [g for g in R if g["lv"] == lv]; line(f"+{lv} all", W)
        for nm, w in (("first", lambda g: g["seq"] == 1), ("later", lambda g: g["seq"] > 1), ("later, none beside", lambda g: g["seq"] > 1 and not g["b"]), ("later, some beside", lambda g: g["seq"] > 1 and g["b"]), ("with lust", lambda g: g["lust"]), ("without lust", lambda g: not g["lust"]), ("later, 8 and more", lambda g: g["seq"] > 1 and g["n"] >= 8), ("first, 8 and more", lambda g: g["seq"] == 1 and g["n"] >= 8)): line(f"+{lv} {nm}", [g for g in W if w(g)])
