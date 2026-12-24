"""Second gather, `label=db:run` each: a member's arrival (first second from h0-6 on within 12 yd of the fought pack's median), its cooldowns from the
later of that and h0, Goremaw's Bite before Shadow Blades, the creatures within 10 yd of an Arms warrior as it casts, and the lust from the stand."""
import collections, json, math, sqlite3, statistics as st, sys
CD = {107574: "Avatar", 227847: "Bladestorm", 446035: "Bladestorm", 167105: "ColossusSmash", 121471: "ShadowBlades", 280719: "SecretTech", 114050: "Ascendance", 191634: "Stormkeeper", 31884: "AvengingWrath", 49028: "DRW"}
LUST = {2825, 32182, 80353}
for arg in sys.argv[1:]:
    lab, rest = arg.split("="); db, run = rest.rsplit(":", 1); run = int(run)
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); q = lambda s, *a: c.execute(s, a).fetchall()
    nm = dict(q("select guid,name from bot")); D = collections.defaultdict(list); dmg = collections.defaultdict(list); gap = []; arms = []; lust = []; uses = 0
    for i, s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party", run):
        H = q("select min(t) from damage_done where run_id=? and instance_id=? and t>? and target in (select id from unit where name='Spirit of Hunger')", run, i, s0 + 100000)[0][0]
        if not H: continue
        fought = {u for u, in q("select distinct target from damage_done where run_id=? and instance_id=? and t between ? and ?", run, i, H - 15000, H + 45000)}
        C = collections.defaultdict(list)
        for t, u, x, y in q("select t,unit,x/100.0,y/100.0 from creature_sample where run_id=? and instance_id=? and hp>0 and t between ? and ?", run, i, H - 40000, H + 60000):
            if u in fought: C[t // 1000].append((x, y))
        P = collections.defaultdict(dict)
        for t, g, x, y in q("select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and t between ? and ?", run, i, H - 40000, H + 60000): P[g][t // 1000] = (x, y)
        cast = collections.defaultdict(list)
        for t, g, p in q("select t,guid,payload from event where run_id=? and instance_id=? and type in('cast_verified','cast_unverified') and t between ? and ?", run, i, H - 40000, H + 60000):
            d = json.loads(p); s = d.get("spell") or d.get("spell_id"); cast[g].append((t, s))
            if s in LUST and t < H + 30000: lust.append(round((t - H) / 1000))
        uses += q("select count(*) from event where run_id=? and instance_id=? and feature='gate' and type='use' and t between ? and ?", run, i, s0 + 130000, H + 10000)[0][0]
        for g, pos in P.items():
            arr = None
            for s in range(H // 1000 - 6, H // 1000 + 60):
                if s in pos and len(C[s]) > 2 and math.dist(pos[s], (st.median(a for a, _ in C[s]), st.median(b for _, b in C[s]))) <= (25 if nm[g][:4] in ("Goug", "Brae") else 12): arr = s; break
            D[nm[g][:4] + " arrival from h0"].append(arr - H // 1000 if arr else 99)
            base = max(H, (arr or 0) * 1000)
            if arr and arr * 1000 <= H + 6000:
                dmg[nm[g][:4]].append(q("select coalesce(sum(amount),0) from damage_done where run_id=? and guid=? and t between ? and ?", run, g, H, H + 30000)[0][0] / 3e7)
            seen = set()
            for t, s in cast[g]:
                n = CD.get(s)
                if n and n not in seen and t >= base - 12000: seen.add(n); D[nm[g][:4] + " " + n].append(round((t - base) / 1000))
                if n in ("Avatar", "Bladestorm", "ColossusSmash") and nm[g].startswith("Gelv") and t // 1000 in pos and H - 25000 < t < H + 30000:
                    near = sum(math.dist(pos[t // 1000], z) <= 10 for z in C[t // 1000]); arms.append((n, near, len(C[t // 1000]), round((t - H) / 1000)))
            gb = [t for t, s in cast[g] if s == 426591]
            for t, s in cast[g]:
                if s == 121471: gap.append(min((round((t - x) / 1000) for x in gb if x <= t), default=None))
    print("==", lab, "gate uses from 130 s to h0+10:", uses, "| lust from h0:", lust)
    for k in sorted(D): print(f"  {k}: {sorted(D[k])} median {st.median(D[k])}")
    print("  damage 0-30 s of members there by h0+6, M/s:", {k: (round(st.mean(v), 2), len(v)) for k, v in dmg.items()})
    print("  s from the last Goremaw's Bite to Shadow Blades:", gap)
    print("  Arms cooldowns with fewer than half of the living fought creatures within 10 yd:", [a for a in arms if a[1] * 2 < a[2]], "of", len(arms))
