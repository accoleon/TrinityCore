"""causes.py ARCHIVE: the seconds of reach.py by place in the key and by what kept the member or the healer: every span, short ones too."""
from reach import *
def cause(k, g, b, e, healer, tank):
    rr = lambda f, t, who: rows(k, f, t, b - 3000, e, who)
    hw = [p["result"] for _, _, p in rr("way", "round", healer)]
    if any(r in ("hold", "patrol_ahead", "back", "walks_on") for r in hw): return "healer's way held"
    own = collections.Counter(p["owner"] for _, _, p in rr("owner", "claim", g))
    if own["boon"] or rows(k, "steer", "leg", b - 12000, e, g) and any(p.get("caller") == "dungeon_gate_use" for _, _, p in rows(k, "steer", "leg", b - 12000, e, g)): return "boon or gate use"
    sh = [p for _, _, p in rows(k, "shelter", "target", b - 15000, e, g)]
    enc = c.execute("select 1 from encounter where instance_id=? and run_id=? and opened_ms<? and ended_ms>? limit 1", (KEYS[k][2], KEYS[k][1], e, b)).fetchone()
    if enc: return "boss fight"
    if sh or any(p for _, _, p in rows(k, "shelter", "entry", b - 15000, e, g)): return "shelter"
    at = {}
    for t, who, p in rows(k, "pull", "chain", b - 40000, b + 1000):
        if p.get("result") == "member_wait": at[who] = p["at"]
        if p.get("result") == "regroup": at[who] = "regroup"
    if g != tank and at.get(g) == "stand" or g == tank and at.get(healer) == "stand": return "walks ahead to the stand"
    if own["kick"]: return "kick"
    if own["hazard"]: return "hazard"
    if g == tank: return "tank draws ahead"
    return "other"
if __name__ == "__main__":
    by = collections.defaultdict(lambda: [0, 0, 0, 100.0, []])
    for k, (label, run, inst, start, end) in KEYS.items():
        healer, sp, _ = spans_of(k); tank = guids(k, 250)[0]
        for g, b, e, f, u, d, hp in sp:
            v = by[cause(k, g, b, e, healer, tank)]; n = (e - b) // 1000 + 1
            v[0] += n; v[1] += 1; v[2] = max(v[2], n); v[3] = min(v[3], hp)
            if n >= 5: v[4].append(f"{label} {sec(k,b):.0f} {SPEC[MEMBERS[g][2]][:3]} {n}")
    for n, v in sorted(by.items(), key=lambda x: -x[1][0]): print(f"{n:26s} {v[0]:4d} s, {v[1]:3d} spans, longest {v[2]:2d} s, lowest health {v[3]:.0f} % | " + ", ".join(v[4]))
