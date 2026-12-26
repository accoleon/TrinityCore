"""The wave's checks from an archive: apart.py DB [UNTIL_SECOND] - per party: deaths (second, member, killer, yards to the healer, saving spells ready),
stretches of the healer more than 40 yd from a tank that fights, stands out of combat, flips of the way lane, seconds between the ridge's first and last pull."""
import sqlite3, sys, math, json, collections as C
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); UNTIL = float(sys.argv[2]) if len(sys.argv) > 2 else 1e9
RUN = db.execute("select max(run_id) from keystone_run").fetchone()[0]
U = {i: (low, e, n) for i, low, e, n in db.execute("select id,low,entry,name from unit")}
SP = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety", 268: "Brewmaster", 62: "Arcane", 266: "Demonology", 260: "Outlaw"}
SAVES = {118038: "Die by the Sword", 97462: "Rallying Cry", 108271: "Astral Shift", 31224: "Cloak of Shadows", 5277: "Evasion", 1966: "Feint", 498: "Divine Protection",
    642: "Divine Shield", 48792: "Icebound Fortitude", 55233: "Vampiric Blood", 48707: "Anti-Magic Shell", 115203: "Fortifying Brew", 45438: "Ice Block", 104773: "Unending Resolve",
    633: "Lay on Hands", 6940: "Blessing of Sacrifice", 1022: "Blessing of Protection"}
CD = {118038: 85, 97462: 180, 108271: 120, 31224: 120, 5277: 120, 498: 60, 642: 210, 48792: 120, 55233: 90, 48707: 45, 115203: 360, 45438: 240, 104773: 180, 633: 420, 6940: 120, 1022: 300}
def stretches(secs, gap=1):
    out = []
    for s in secs:
        if out and s - out[-1][1] <= gap: out[-1][1] = s
        else: out.append([s, s])
    return out
for kid, inst, st, route, level in db.execute("select id,instance_id,started_ms,route,level from keystone_run where run_id=?", (RUN,)).fetchall():
    M = {g: (n, r, SP.get(s, str(s)), s) for g, n, r, s in db.execute("select guid,name,role,spec from keystone_member where keystone_run=?", (kid,))}
    T = next(g for g in M if M[g][1] == "tank"); H = next(g for g in M if M[g][1] == "healer"); q = ",".join(map(str, M))
    P = C.defaultdict(dict); end = 0
    for t, g, x, y, z, hp, mx, f in db.execute(f"select t,guid,x,y,z,hp,max_hp,flags from member_sample where run_id=? and guid in ({q}) and t>=? and t<=?", (RUN, st, st + int(UNTIL * 1000))):
        P[(t - st) // 1000][g] = (x / 100, y / 100, hp, f, z / 100); end = max(end, (t - st) // 1000)
    d = lambda s, a, b: math.dist(P[s][a][:2], P[s][b][:2]) if a in P[s] and b in P[s] else None
    print(f"== {M[T][0]} +{level} {route}, to second {end}")
    casts = C.defaultdict(dict)
    for t, g, p in db.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({q}) and feature='rotation' and type in('cast','cast_verified') and t>=? order by t", (RUN, st - 60000)):
        s = json.loads(p).get("spell"); 
        if s in SAVES: casts[g][s] = casts[g].get(s, []) + [(t - st) / 1000]
    known = {g: set(casts[g]) for g in M}
    deaths = []
    for t, g, src, sp, mx in db.execute(f"select t,guid,source,spell,max_hp from damage_taken where run_id=? and guid in ({q}) and killed>0 and t between ? and ? order by t", (RUN, st, st + int(UNTIL * 1000))):
        s = (t - st) / 1000; k = int(s); yd = next((v for v in (d(j, g, H) for j in range(k, k - 3, -1)) if v is not None), None)
        alive = any(P[j].get(H, (0, 0, 0))[2] > 0 for j in range(k - 2, k + 1))
        ready = [SAVES[x] + ("" if o == g else " (healer)") for o in {g, H} for x in known[o] if x in CD and (o == g) != (x in (633, 6940, 1022)) and all(not (c <= s < c + CD[x]) for c in casts[o][x])]
        deaths.append(s); print(f"  DEATH {'FIRST ' if len(deaths) == 1 else ''}{s:.1f} {M[g][2]} by {U.get(src, (0, 0, '?'))[2]} spell {sp}, {'%.0f' % yd if yd is not None else '-'} yd from a {'living' if alive else 'dead'} healer; ready: {', '.join(ready) or 'none known'}")
    if not deaths: print("  no death")
    far = [s for s in sorted(P) if (v := d(s, T, H)) is not None and v > 40 and P[s][T][3] & 4 and P[s][T][2] > 0 and P[s][H][2] > 0]
    print("  healer > 40 yd from the fighting tank:", ", ".join(f"{a}-{b} s ({max(d(s, T, H) for s in range(a, b + 1) if s in P and d(s, T, H)):.0f} yd)" for a, b in stretches(far)) or "never", "| longer than 3 s:", sum(b - a + 1 > 3 for a, b in stretches(far)))
    n = far2 = 0; by = C.Counter()
    for s in P:
        for g in M:
            if g in (T, H) or g not in P[s] or H not in P[s] or P[s][g][2] <= 0 or P[s][H][2] <= 0 or not P[s][g][3] & 4: continue
            n += 1
            if d(s, g, H) > 40: far2 += 1; by[M[g][2]] += 1
    print(f"  dealers beyond 40 yd in combat {100 * far2 / max(1, n):.1f}% {dict(by)}")
    calm = [s for s in sorted(P) if s > 5 and not any(P[s][g][3] & 4 for g in P[s])]
    def stood(a, b):
        """the longest time the tank stays within 8 yards of a place"""
        best = i = 0; T_ = [s for s in range(a, b + 1) if T in P[s]]
        for j in range(len(T_)):
            while math.dist(P[T_[i]][T][:2], P[T_[j]][T][:2]) > 8: i += 1
            best = max(best, T_[j] - T_[i] + 1)
        return best
    print("  out of combat 20 s and more (the longest stand of the tank in it):", ", ".join(f"{a}-{b} s ({b - a + 1}, stands {stood(a, b)})" for a, b in stretches(calm) if b - a + 1 >= 20) or "none")
    last = {}; worst = C.Counter(); run = C.Counter()
    for t, g, p in db.execute(f"select t,guid,payload from event_row where run_id=? and guid in ({q}) and feature='way' and type='round' and t between ? and ? order by t", (RUN, st, st + int(UNTIL * 1000))):
        j = json.loads(p); r = j["result"]
        if r == "clear": last[g] = (t, last.get(g, (0, 0))[1], True); continue
        sid = j.get("spawn_id")
        if g in last and last[g][2] and last[g][1] == sid and t - last[g][0] <= 2000: run[g] += 1; worst[g] = max(worst[g], run[g])
        elif g not in last or last[g][1] != sid or last[g][2]: run[g] = 0
        last[g] = (t, sid, False)
    print("  same creature let go and met again within 2 s, most in a row:", {M[g][2]: v for g, v in worst.items()} or 0)
    kills = [(U[u][2], round((b - st) / 1000), round((e - st) / 1000) if e else None, by, hp) for u, b, e, by, hp in db.execute("select unit,begin_ms,end_ms,end_by,end_hp from creature_combat where run_id=? and instance_id=? and boss=1 and begin_ms>=? order by begin_ms", (RUN, inst, st))]
    print("  bosses:", kills)
    ridge = [round((b - st) / 1000) for b, in db.execute("select begin_ms from creature_combat where run_id=? and instance_id=? and boss=0 and begin_ms>=? and begin_x between 4380 and 4530 and begin_y between -5550 and -5320 order by begin_ms", (RUN, inst, st))]
    if ridge: print(f"  ridge pulls {ridge[0]}-{ridge[-1]} s: {ridge[-1] - ridge[0]} s")
