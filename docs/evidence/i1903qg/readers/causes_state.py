"""near(x, spec): trash seconds in which the member is alive and within 40 yd of the tank."""
import bisect, math
def at(p, t):
    j = bisect.bisect_left(p, (t,)); c = [q for q in p[max(0, j - 1):j + 1] if abs(q[0] - t) <= 6]
    return c[0][1:] if c else None
def near(x, sp, yd=40):
    ps = sorted(x.s["pos"][sp]); tk = sorted(x.s["pos"]["Blood"]); out = set()
    for i in x.trash:
        if any(s == sp and u <= i < v for s, u, v in x.s["dead"]): continue
        p, q = at(ps, i), at(tk, i)
        if not (p and q and math.dist(p, q) > yd): out.add(i)
    return out
