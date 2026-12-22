"""stack.py DB RUN OUT.txt: the stacked first gather of six +24 parties beside the reference 26582959, seconds from the first damage (reference: fight second 20.8).
Per 5 s creatures left, damage by member, health, healing; health lost by source; defensives, stops and raid cooldowns with their times; for each party the first death with its last 6 s,
the defensives ready then, and the reference at that second. A defensive is ready when it was not cast within its cooldown (the longest cooldown the server logged for it, else DEFAULT_CD).
Run with `uv run --with click --with zstandard`."""
import importlib.machinery, importlib.util, sys, json, bisect, statistics as st, collections as C
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight"); sys.path.insert(0, str(ROOT / "tools/lib"))
l = importlib.machinery.SourceFileLoader("mpc", str(ROOT / "tools/mplus-compare/mplus-compare")); sp = importlib.util.spec_from_loader("mpc", l)
mpc = importlib.util.module_from_spec(sp); l.exec_module(mpc)
db, run, out = sys.argv[1], sys.argv[2], open(sys.argv[3], "w"); N, B, R0 = 90, 5, 20.8
P_ = lambda *a: print(*a, file=out)
med = lambda v: st.median(v) if v else None
f = lambda v, z="%.0f": "-" if v is None else z % v
SH = {"Monk-Brewmaster": "Brew", "Shaman-Restoration": "Resto", "Druid-Feral": "Feral", "Warrior-Arms": "Arms", "Rogue-Outlaw": "Outlaw"}; ORD = ["Brew", "Arms", "Feral", "Outlaw", "Resto"]
DEF = {"Brew": {115203: 360, 322507: 45, 1241059: 45, 122278: 120, 122783: 90, 132578: 120, 322101: 5, 119582: 10, 115399: 120},
       "Resto": {108271: 120, 98008: 174, 108280: 130, 114052: 180, 79206: 90, 198103: 300, 5394: 24, 16191: 180},
       "Feral": {61336: 120, 22812: 60, 5487: 0, 22842: 36, 108238: 90, 124974: 90, 319454: 300}, "Arms": {118038: 85, 97462: 180, 202168: 25, 190456: 12, 383762: 180, 23920: 25},
       "Outlaw": {5277: 120, 31224: 120, 185311: 30, 1966: 15, 1856: 120}}
STOP = {119381, 116844, 115078, 192058, 46968, 107570, 99, 5211, 408, 2094, 1776, 1833, 116705, 57994, 106839, 6552, 1766, 78675, 197214, 51490, 1330, 5246, 392983, 102793, 132469}
ITEM = {1295247, 6262, 271884}
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs")); act, ab = ref.master(); pl = ref.players(); own = ref.owner(); W = {a: SH[p["spec"]] for a, p in pl.items()}
try: SPELLS = mpc.Spells(ab)
except Exception: SPELLS = None
def nm(s):
    n = ab.get(s)
    if not n and SPELLS: n = SPELLS.name(s)
    return "melee" if s in (0, 1) else f"{n or '?'}"
O = mpc.Ours(f"{db}:{run}"); PS = O.parties(24)
CD = C.Counter()
for (p,) in O.q("select payload from event where feature='cooldown' and type='cast'"):
    d = json.loads(p); CD[d["spell"]] = max(CD[d["spell"]], d.get("cooldown_ms") or 0)
def bins(ev):
    v = [0.0] * (N // B)
    for t, a in ev:
        if 0 <= t < N: v[int(t // B)] += a
    return v
def hpat(v, t):
    i = bisect.bisect_right([x[0] for x in v], t); return v[i - 1][1] if i else 100.0
def side(dmg, life, hp, heal, taken, casts, deaths):
    return dict(dmg={m: bins(dmg[m]) for m in ORD}, left=[sum(a <= (b + 1) * B and (z is None or z > (b + 1) * B) for a, z in life.values()) for b in range(N // B)],
                met=len(life), killed=[sum(z is not None and z <= (b + 1) * B for a, z in life.values()) for b in range(N // B)], tank=[hpat(hp["Brew"], (b + 1) * B) for b in range(N // B)], tmin=[min([x[1] for x in hp["Brew"] if b * B <= x[0] < (b + 1) * B] or [hpat(hp["Brew"], b * B)]) for b in range(N // B)],
                low=[min(min([x[1] for x in hp[m] if b * B <= x[0] < (b + 1) * B] or [hpat(hp[m], b * B)]) for m in ORD[1:]) for b in range(N // B)], heal=bins(heal), taken=taken, casts=casts, hp=hp, deaths=deaths, life=life)
def reference():
    dm, life, hp, hl, tk, cs = C.defaultdict(list), {}, C.defaultdict(list), [], [], C.defaultdict(list); npc = lambda i: act.get(i, {}).get("type") == "NPC" and i not in own
    for a, v in mpc.ref_player_damage(ref, R0 - 2, R0 + 95).items():
        for x in v: dm[W[a]].append((x[0] - R0, x[2])); life.setdefault(tuple(map(int, x[5].split("."))), [x[0] - R0, None])
    for e in ref.events("DamageTaken", "Friendlies", R0 - 2, R0 + 95):
        t = ref.fs(e["timestamp"]) - R0
        if e.get("targetID") in pl:
            s = e.get("sourceID"); tk.append((t, W[e["targetID"]], act.get(s, {}).get("name") if npc(s) else "self", e.get("abilityGameID"), e.get("amount", 0), e.get("absorbed", 0)))
            if npc(s): v = life.setdefault((s, e.get("sourceInstance") or 0), [t, None]); v[0] = min(v[0], t)
    for u in json.load(open("/tmp/gz-ref.json")):
        x = (u["actor"], u["inst"])
        if x in life and "death" in u: life[x][1] = u["death"] - R0
    for e in ref.events("Healing", "Friendlies", R0 - 2, R0 + 95):
        if e.get("type") == "heal" and e.get("targetID") in pl: hl.append((ref.fs(e["timestamp"]) - R0, e.get("amount", 0)))
    for x, v in ref.positions().items():
        a = int(x.split(".")[0])
        if a in pl: hp[W[a]] = [(q[0] - R0, 100 * q[4] / q[5]) for q in v if q[5]]
    for a, v in mpc.ref_player_casts(ref, R0 - 10, R0 + 95, 300).items():
        for x in v: cs[W[a]].append((x[0] - R0, x[1]))
    return side(dm, life, hp, hl, tk, cs, [])
def ours(P):
    G = {g: SH[m["spec"]] for g, m in P.members.items()}; name = {m["name"]: G[g] for g, m in P.members.items()}; lo, hi = P.start, P.start + 230000
    rows = O.rows(list(G), "damage", ("done", "taken"), lo, hi, P.run); D = [(t, g, d) for t, g, d in rows if "amount" in d and d.get("target_entry")]; T0 = min(t for t, g, d in D); k = lambda t: (t - T0) / 1000
    dm, life, hp, hl, tk, cs = C.defaultdict(list), {}, C.defaultdict(list), [], [], C.defaultdict(list)
    for t, g, d in D:
        dm[G[g]].append((k(t), d["amount"])); v = life.setdefault(d["target_guid"], [k(t), None])
        if d.get("killed"): v[1] = k(t)
    for t, g, d in rows:
        if "health_removed" not in d: continue
        npc = bool(d.get("source_entry")) and not str(d.get("source_guid", "")).startswith(("Player", "Pet"))
        tk.append((k(t), G[g], d["source"] if npc else "self", d.get("spell") or 0, d["health_removed"], d.get("absorbed") or 0))
        if npc and str(d["source_guid"]).startswith("Creature"): v = life.setdefault(d["source_guid"], [k(t), None]); v[0] = min(v[0], k(t))
        if d.get("max_hp"): hp[G[g]].append((k(t), 100 * d["hp"] / d["max_hp"]))
    for t, g, d in O.rows(list(G), "heal", "done", lo, hi, P.run):
        if d.get("target") in name:
            hl.append((k(t), d["effective"]))
            if d.get("target_max_hp"): hp[name[d["target"]]].append((k(t), d["target_hp_pct"]))
    dt = sorted((k(x), G[g]) for g, v in P.deaths.items() for x in v)
    for x, m in dt: hp[m].append((x, 0.0))
    for v in hp.values(): v.sort(key=lambda x: x[0])
    for g in G:
        for x in mpc.dedupe_casts(mpc.our_casts(P, g, lo, hi, ("rotation", "heal", "cooldown", "kick", "item", "lust"))): cs[G[g]].append((k(x[0]), x[1]))
    r = side(dm, life, hp, hl, tk, cs, dt); r["name"] = P.suffix; r["wipe"] = next((k(w) for w in P.wipes), None); r["t0"] = (T0 - P.start) / 1000; return r
R = reference(); A = [ours(P) for P in PS]
P_("party | first damage after the key's start | creatures met | killed in 60 s | party damage 60 s, M (reference 303) | healing 60 s, M | deaths: second member | wiped")
for a in A: P_(a["name"], "|", f(a["t0"], "%.1f"), "|", a["met"], "|", a["killed"][60 // B - 1], "|", f(sum(sum(v[:60 // B]) for v in a["dmg"].values()) / 1e6), "|", f(sum(a["heal"][:60 // B]) / 1e6, "%.1f"), "|", " ".join(f"{t:.0f} {m}" for t, m in a["deaths"][:6]) or "-", "|", f(a["wipe"]))
P_("reference | %.1f | %d | %d | %.0f | %.1f | none" % (R0, sum(v[0] < 60 for v in R["life"].values()), R["killed"][60 // B - 1], sum(sum(v[:60 // B]) for v in R["dmg"].values()) / 1e6, sum(R["heal"][:60 // B]) / 1e6))
P_("\nper 5 s, reference / median of %d parties: creatures left | killed | damage M Brew Arms Feral Outlaw Resto | tank health at the end, lowest | lowest other member | healing M | health lost M tank, others" % len(A))
def lost(S, b, tank): return sum(x[4] for x in S["taken"] if b * B <= x[0] < (b + 1) * B and (x[1] == "Brew") == tank) / 1e6
for b in range(N // B):
    m = lambda g: med([g(a) for a in A]); q = lambda g, z="%.0f": f(g(R), z) + "/" + f(m(g), z)
    P_(f"{b * B:2d}-{b * B + B} |", q(lambda s: s["left"][b]), "|", q(lambda s: s["killed"][b]), "|", " ".join(q(lambda s, x=x: s["dmg"][x][b] / 1e6, "%.1f") for x in ORD), "|", q(lambda s: s["tank"][b]), q(lambda s: s["tmin"][b]), "|", q(lambda s: s["low"][b]), "|", q(lambda s: s["heal"][b] / 1e6, "%.1f"), "|", q(lambda s: lost(s, b, True), "%.1f"), q(lambda s: lost(s, b, False), "%.1f"))
P_("\nhealth lost in the first 60 s by source, M: reference / median of the parties (absorbed in brackets)")
def src(S):
    c = C.defaultdict(lambda: [0, 0])
    for t, m, s, sp_, a, z in S["taken"]:
        if 0 <= t < 60: x = c[("tank" if m == "Brew" else "others", s, nm(sp_))]; x[0] += a / 1e6; x[1] += z / 1e6
    return c
rs, os_ = src(R), [src(a) for a in A]; keys = set(rs) | {k for o in os_ for k in o}
mo = {k: [med([o.get(k, [0, 0])[i] for o in os_]) for i in (0, 1)] for k in keys}
for k in sorted(keys, key=lambda k: -max(rs.get(k, [0, 0])[0], mo[k][0]))[:26]: r = rs.get(k, [0, 0]); P_(f"{k[0]} | {k[1]} | {k[2]} | {r[0]:.2f} ({r[1]:.2f}) / {mo[k][0]:.2f} ({mo[k][1]:.2f})")
P_("\ndefensives, raid cooldowns, stops and potions, seconds: reference, then each party (until its wipe)")
for m in ORD:
    want = set(DEF[m]) | STOP | ITEM | {2825, 32182, 192077}
    ids = {s for S in [R] + A for t, s in S["casts"][m] if s in want and -8 <= t < N}
    for s in sorted(ids, key=nm):
        g = lambda S, e=N: ",".join("%.0f" % t for t, x in S["casts"][m] if x == s and -8 <= t < e) or "-"
        P_(f"{m} {nm(s)} {s} | ref {g(R)} | " + " | ".join(f"{a['name']} {g(a, min(N, a['wipe'] or N))}" for a in A))
P_("\nfirst deaths")
for a in A:
    if not a["deaths"]: P_(f"== {a['name']}: none"); continue
    t, m = a["deaths"][0]; P_(f"== {a['name']}: {m} at {t:.1f} s, creatures left {sum(x <= t and (z is None or z > t) for x, z in a['life'].values())} (reference {sum(x <= t and (z is None or z > t) for x, z in R['life'].values())}), all deaths {' '.join('%.0f %s' % x for x in a['deaths'][:5])}")
    P_("  health %: " + " ".join("%d:%.0f" % (s, hpat(a["hp"][m], t - s)) for s in (10, 8, 6, 5, 4, 3, 2, 1)) + " s before | the reference's " + m + " then: " + " ".join("%d:%.0f" % (s, hpat(R["hp"][m], t - s)) for s in (6, 4, 2, 0)))
    def hits(S, lo, hi, who):
        c = C.defaultdict(lambda: [0, 0, 0])
        for x in S["taken"]:
            if lo <= x[0] <= hi and x[1] == who: v = c[(x[2], nm(x[3]))]; v[0] += 1; v[1] += x[4] / 1e3; v[2] += x[5] / 1e3
        return "; ".join(f"{k[0]} {k[1]} x{v[0]} {v[1]:.0f}k" + (f" (+{v[2]:.0f}k absorbed)" if v[2] > 1 else "") for k, v in sorted(c.items(), key=lambda z: -z[1][1])[:7]) or "nothing"
    P_("  last 6 s: " + hits(a, t - 6, t + .05, m)); P_("  the reference's " + m + ", same 6 s: " + hits(R, t - 6, t + .05, m))
    rd = []
    for s, cd in DEF[m].items():
        u = [x for x, y in a["casts"][m] if y == s and x <= t]; c_ = max(CD.get(s, 0) / 1000, cd)
        ever = any(y == s for b in A for x, y in b["casts"][m])
        if c_ < 20 or (not ever and s not in {y for x, y in R["casts"][m]}): continue
        rd.append(f"{nm(s)} " + ("ready" if not u or t - u[-1] >= c_ else f"used {t - u[-1]:.0f} s before") + ("" if ever else ", never cast by ours"))
    if not any(y in ITEM and x <= t for x, y in a["casts"][m]): rd.append("health potion not used")
    P_("  defensives of its own: " + "; ".join(rd))
    he = [(x, y) for x, y in a["casts"]["Resto"] if t - 6 <= x <= t]; P_("  the healer's casts: " + ", ".join(f"{nm(y)} {x - t:.1f}" for x, y in he))
    rr = [(x, w, y) for w in ORD for x, y in R["casts"][w] if t - 6 <= x <= t + 1 and (y in DEF[w] or y in STOP or y in ITEM)]
    P_("  the reference in t-6..t+1: " + (", ".join(f"{w} {nm(y)} {x - t:+.1f}" for x, w, y in sorted(rr)) or "no defensive or stop") + " | its healer: " + ", ".join(nm(y) for x, y in R["casts"]["Resto"] if t - 6 <= x <= t))
json.dump({"wipe": [a["wipe"] for a in A]}, open("/tmp/hl/stack.json", "w"))
P_("\nfrom the moment all 17 creatures are in the fight (reference: 15 s after its first damage; ours at once): damage M of 45 s, by member; the lowest other member's health; health lost by the others M")
w = lambda S, a: " ".join("%s %.0f" % (m, sum(S["dmg"][m][a // B:(a + 45) // B]) / 1e6) for m in ORD) + " | all %.0f" % (sum(sum(S["dmg"][m][a // B:(a + 45) // B]) for m in ORD) / 1e6) + " | %.0f" % min(S["low"][a // B:(a + 45) // B]) + " | %.1f" % sum(lost(S, b, False) for b in range(a // B, (a + 45) // B))
P_("reference | " + w(R, 15))
for a in A: P_(a["name"], "|", w(a, 0))
P_("\n60 to 75 s: lowest health by member, and the hits on the healer (health removed, k)")
for S, n in [(R, "reference")] + [(a, a["name"]) for a in A]:
    P_(n, "|", " ".join("%s %.0f" % (m, min([x[1] for x in S["hp"][m] if 60 <= x[0] < 75] or [hpat(S["hp"][m], 60)])) for m in ORD), "|", ", ".join("%.1f %s %.0f" % (x[0], nm(x[3]), x[4] / 1e3) for x in sorted(S["taken"]) if 58 <= x[0] < 68 and x[1] == "Resto" and x[4] > 5e4))
P_("\nFeast of Misery and Razor Dive on the others, seconds of the first ticks (a new cast after 4 s without one); most members hit at one second")
for S, n in [(R, "reference")] + [(a, a["name"]) for a in A]:
    o = []
    for sp_ in ("Feast of Misery", "Razor Dive"):
        t = sorted(x[0] for x in S["taken"] if nm(x[3]) == sp_ and x[1] != "Brew" and x[0] < 75); s = [x for i, x in enumerate(t) if not i or x - t[i - 1] > 4]; o.append(sp_ + " " + " ".join("%.0f" % x for x in s) + f" ({len(t)} hits)")
    P_(n, "|", " | ".join(o))
P_("\nSpirit of Hunger 245855: seconds it joined and died; the 17 (reference: first 17 met) all dead at; deaths in the window")
def spirits(life, is_): return " ".join("%.0f-%s" % (v[0], f(v[1])) for x, v in sorted(life.items(), key=lambda z: z[1][0]) if is_(x) and v[0] < 90) or "-"
def clear(life):
    v = sorted(life.values(), key=lambda z: z[0])[:17]; return f(max(z[1] for z in v)) if all(z[1] is not None for z in v) else "%d left" % sum(z[1] is None for z in v)
P_("reference |", spirits(R["life"], lambda x: act[x[0]].get("gameID") == 245855), "|", clear(R["life"]), "| none")
for a in A: P_(a["name"], "|", spirits(a["life"], lambda x: "-245855-" in x), "|", clear(a["life"]), "|", len(a["deaths"]), "| recorded to %.0f s" % max(t for t, *_ in a["taken"]))
P_("\none tick on each member, k with the absorbed part: median (highest) of the first 75 s, reference / all parties; count a party")
for sp_ in ("Razor Dive", "Feast of Misery", "Rotten Supplies", "melee"):
    o = []
    for m in ORD:
        r = [(x[4] + x[5]) / 1e3 for x in R["taken"] if nm(x[3]) == sp_ and x[1] == m and x[0] < 75 and x[4] + x[5] > 0 and x[2] != "self"]; u = [(x[4] + x[5]) / 1e3 for a in A for x in a["taken"] if nm(x[3]) == sp_ and x[1] == m and x[0] < min(75, a["wipe"] or 75) and x[4] + x[5] > 0 and x[2] != "self"]
        o.append(f"{m} {f(med(r))} ({f(max(r, default=None))}) n {len(r)} / {f(med(u))} ({f(max(u, default=None))}) n {len(u) / len(A):.1f}")
    P_(sp_, "|", " | ".join(o))
