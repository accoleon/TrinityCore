"""The plans of plans.py on the logged hits and heals of the three +24 Brewmasters at the three bosses (check_model.py), at hit sizes x0.9, 1.0, 1.1 and healing x1.0, 0.85, 0.7:
a healer that adds 100k a second under 85% health as in ../i1903fd: cells of nine a boss in which the tank dies and the mean of its lowest health. The rules were chosen on the first Brewmaster; the two others are held out.
usage: PYTHONPATH=/tmp/i1903fd python3 logs.py"""
import sys
from norm import *
import check_model as C
from plans import *
HEAVY = {"Nalorakk": {1297797: True}, "Hoardmonger": {1234681: False, 1235125: False}, "Sentinel": {1235658: False}}       # the casts the scripts declare; armored?
def heavies(r, lo, hi, b, k):
    out = []
    for h in r["hits"]:
        if lo <= h["t"] <= hi and h["sp"] in HEAVY[b] and h["net"] > 0 and not h.get("tick") and h["net"] > .3 * (h["mx"] or 1465e3) and (not out or h["t"] - lo - out[-1][0] > 5): out.append((h["t"] - lo, h["net"] * k / (h["mx"] or 1465e3), HEAVY[b][h["sp"]]))
    return out
def cell(r, lo, hi, b, kw, k, s, least):
    rr = dict(r, hits=[dict(h, net=h["net"] * k, oabs=h["oabs"] * k) for h in r["hits"] if lo <= h["t"] <= hi])
    hv = heavies(r, lo, hi, b, k); plan = Plan([h for h in hv if h[1] >= least or kw.get("fb", "deadly") == "deadly" and not kw.get("ci")], **kw)
    return C.replay(rr, lo, hi, "rules", s, plan, extra=100e3)
if __name__ == "__main__":
    R = [(n, ref(c)) for c, n in REFS]
    for name, kw, least in [(n, k, l) for n, k in CANDS[:7] + CANDS[8:9] for l in ((.9, .3) if "ci" in k else (.9,))]:
        print(f"{name}, heavy from {least:.0%}")
        for b in C.BOSSES:
            out = []
            for n, r in R:
                lo, hi = C.windows(r)[b]; x = [cell(r, lo, hi, b, kw, k, s, least) for k in (.9, 1.0, 1.1) for s in (1.0, .85, .7)]
                out.append(f"{n[4:]:9} dies {sum(bool(y.dead) for y in x)}/9 at {sorted(round(y.dead[0]) for y in x if y.dead)} low {st.mean(max(0, y.low) for y in x):.0%}")
            print(f"   {b:12}", " | ".join(out), flush=True)
