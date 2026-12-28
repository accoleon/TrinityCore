"""rates.py DB...: what a Glacial Tomb loses a second by members that aim at it and by members that do not (aim: the member's target in its samples), by the
number of other creatures struck, beside `DamagePerCreature` x (1 - FOCUS_SHARE) from the key's last capacity row; the share of aimed seconds."""
import sqlite3, sys, json, collections, bisect, statistics as st
TOMB, STEP = 246591, 500
def load(db):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    unit = {i: (e, low) for i, e, low in c.execute("select id,entry,low from unit")}
    fits = collections.defaultdict(list)
    for i, t, p in c.execute("select instance_id,t,payload from event_row where type='capacity' order by t"):
        j = json.loads(p)
        if j.get("d1") and j.get("aoe_exp"): fits[i].append((t, j["d1"], j["aoe_exp"]))
    for k, (inst,) in enumerate(c.execute("select distinct instance_id from keystone_run order by 1").fetchall()):
        run, m = c.execute("select id,started_ms from keystone_run where instance_id=? order by id desc", (inst,)).fetchone()
        mem = {g: (n, ro, s) for g, n, ro, s in c.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (run,))}
        waves = []
        for u, b, e, x, y, hp in c.execute("select unit,begin_ms,end_ms,begin_x,begin_y,max_hp from creature_combat where instance_id=? order by begin_ms", (inst,)):
            if unit[u][0] != TOMB: continue
            if not waves or b - waves[-1][0] > 1500: waves.append((b, []))
            waves[-1][1].append((u, b, e or b, x, y, hp))
        yield c, inst, chr(97 + k), m, mem, unit, waves, fits[inst]
def hits(c, inst, a, b):
    out = []
    for q in ("select t,guid,target,amount from damage_done", "select t,guid,target,original from damage_white", "select t,guid,target,original from damage_pet_white"):
        out += [(t, g, tg, n or 0) for t, g, tg, n in c.execute(q + " where instance_id=? and t between ? and ?", (inst, a, b))]
    return sorted(out)
def aims(c, inst, a, b):
    out = collections.defaultdict(list)
    for t, g, tg in c.execute("select t,guid,target from member_sample where instance_id=? and t between ? and ? order by t", (inst, a - 1500, b)): out[g].append((t, tg or 0))
    return out
def aim_at(rows, t):
    i = bisect.bisect_right(rows, (t, 1 << 60)) - 1
    return rows[i][1] if i >= 0 else None
if __name__ == "__main__":
    for db in sys.argv[1:]:
        free, model, aimed, share = collections.defaultdict(list), collections.defaultdict(list), collections.defaultdict(list), [0, 0]
        for c, inst, key, m, mem, unit, waves, fit in load(db):
            for w, tombs in waves:
                end = max(e for _, _, e, *_ in tombs)
                H, A = hits(c, inst, w, end), aims(c, inst, w, end)
                f = [q for q in fit if q[0] <= w]
                for u, b, e, x, y, hp in tombs:
                    for t in range(b, e - STEP, STEP):
                        by, others = collections.Counter(), set()
                        for h in H[bisect.bisect_left(H, (t,)):bisect.bisect_left(H, (t + STEP,))]:
                            if h[2] == u: by[h[1]] += h[3]
                            elif unit[h[2]][0] != TOMB: others.add(h[2])
                        un = 0
                        for g in mem:
                            at = aim_at(A.get(g, []), t + STEP // 2) == u
                            if mem[g][1] not in ("tank", "healer", "TANK", "HEALER"): share[1] += 1; share[0] += at
                            if at: aimed[mem[g][2]].append(by[g] * 1000 / STEP)
                            else: un += by[g]
                        band = min(len(others) // 4 * 4, 16)
                        free[band].append(un * 1000 / STEP)
                        if f: model[band].append(.7 * f[-1][1] * (max(1, len(others) + len(tombs))) ** (f[-1][2] - 1))
        print("==", db.split("/")[-1], f"dealer on this one tomb {100*share[0]/max(1,share[1]):.0f} % of its samples")
        for b in sorted(free): print(f"  others struck in 0.5 s {b}-{b+3}: n {len(free[b])} a tomb loses to members not aiming, k/s: mean {st.mean(free[b])/1e3:.0f} quartiles {[round(q/1e3) for q in st.quantiles(free[b],n=4)]} | model mean {st.mean(model[b] or [0])/1e3:.0f}")
        print("  a member aiming at it, k/s mean by spec:", {s: (len(v), round(st.mean(v) / 1e3)) for s, v in sorted(aimed.items()) if len(v) > 9})
