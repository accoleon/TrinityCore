"""tombs.py DB WAVE.txt [-v]: every enemy root of a wave's parties (rows root_held / root_ended): seconds held, how it ended (the tomb creature 246591 broken, the member's own spell, other),
where the member stood when the next Pulverize 1240280 landed (row strike_landed: yards from the area's edge, negative inside), hit or not, damage on its tomb and dealers. Then every
Pulverize hit with what the member did before it, the totals and the acceptance."""
import json, sqlite3, sys, collections as C, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True, timeout=60); L = [x.split() for x in open(sys.argv[2])]; V = "-v" in sys.argv
start = {x[1]: int(x[0]) for x in L if len(x) > 2 and x[2] == "instance"}; over = {x[1]: int(x[0]) for x in L if len(x) > 2 and x[2] == "over"}; why = {x[1]: " ".join(x[3:]) for x in L if len(x) > 2 and x[2] == "over"}
FREE = {768: "Cat Form", 5487: "Bear Form", 24858: "Moonkin Form", 116841: "Tiger's Lust", 58875: "Spirit Walk", 31224: "Cloak of Shadows", 227847: "Bladestorm", 446035: "Bladestorm", 1044: "Blessing of Freedom", 642: "Divine Shield", 48707: "Anti-Magic Shell", 48265: "Death's Advance", 212552: "Wraith Walk"}
CL = {1: "Warrior", 2: "Paladin", 4: "Rogue", 6: "DeathKnight", 7: "Shaman", 10: "Monk", 11: "Druid"}; md = lambda v: round(st.median(v), 2) if v else None; T = []; HIT = []
for s, a in sorted(start.items()):
    z = over.get(s, a + 900000); M = {g: CL.get(k, k) for g, n, k in c.execute("select guid,name,class from bot where name like ?", ("%" + s,))}; q = ",".join(map(str, M)); w = f"t between {a} and {z} and guid in ({q})"
    av = [(t, g, json.loads(p)) for t, g, p in c.execute(f"select t,guid,payload from event where {w} and feature='avoid' and type='hazard' order by t,id")]
    hit = [(t, g, json.loads(p)) for t, g, p in c.execute(f"select t,guid,payload from event where {w} and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280 order by t")]
    done = [(t, g, u, v, k) for t, g, u, v, k in c.execute(f"select t,guid,json_extract(payload,'$.target_guid'),json_extract(payload,'$.amount'),json_extract(payload,'$.killed') from event where {w} and feature='damage' and type='done' and json_extract(payload,'$.target_entry')=246591 order by t")]
    cast = [(t, g, FREE[p]) for t, g, p in c.execute(f"select t,guid,json_extract(payload,'$.spell') from event where {w} and feature='rotation' and type='cast_verified' and json_extract(payload,'$.spell') in ({','.join(map(str, FREE))}) order by t")]
    died = [(t, g) for t, g in c.execute(f"select t,guid from event where {w} and feature='death' and type='died'")]; kills = [(t, u) for t, g, u, v, k in done if k]; used = set()
    print(f"\n{s}: {why.get(s, 'running')}, {len(died)} deaths, {len(hit)} Pulverize hits")
    pulv = [(t, g, d) for t, g, d in av if d["what"] == "strike_landed" and d["spell_id"] == 1240280]
    for t, g, d in av:
        if d["what"] != "root_ended": continue
        held = d["held_ms"] / 1000; b0 = t - d["held_ms"]
        k = next(((x, u) for x, u in kills if abs(x - t) < 350 and u not in used), None); own = next((n for x, g2, n in cast if g2 == g and -700 < x - t < 700), None)
        if own and k and abs(k[0] - t) > 120: k = None
        if k: used.add(k[1])
        by = C.Counter(); n0 = None
        for x, g2, u, v, _ in done:
            if k and u == k[1]: by[M[g2]] += v; n0 = n0 or x
        dead = any(g2 == g and abs(x - t) < 400 for x, g2 in died); p = next((x for x in pulv if x[1] == g and b0 < x[0] < b0 + 12000), None)
        h = p and any(g2 == g and abs(x - p[0]) < 700 for x, g2, _ in hit); free = (p[0] - t) / 1000 if p else None; how = "died" if dead else "broken" if k else own or "other"
        T.append((M[g], held, how, free, p and p[2]["edge_yd"], h, sum(by.values()), len(by), (n0 - b0) / 1000 if n0 else None))
        if V: print(f"  {(b0 - a) / 1000:6.1f} {M[g]:11} held {held:4.1f} {how:18}" + (f" Pulverize {free:5.1f} s after, {p[2]['edge_yd']:6.1f} yd {'HIT' if h else '-'}" if p else " no Pulverize") + (f"  {sum(by.values()) / 1e6:.2f}M {dict((x, round(v / 1e6, 2)) for x, v in by.most_common())} first {(n0 - b0) / 1000:.1f}" if n0 else ""))
    for t, g, d in hit:
        r = [(x, e) for x, g2, e in av if g2 == g and t - 9000 < x <= t + 200]; en = [x for x, e in r if e["what"] == "root_ended"]; ho = [x for x, e in r if e["what"] == "root_held"]
        state = "never held" if not ho and not en else "held" if ho and (not en or ho[-1] > en[-1]) else f"free {(t - en[-1]) / 1000:.1f} s"; HIT.append((M[g], state))
        print(f"  HIT {(t - a) / 1000:6.1f} {M[g]:11} {state}; " + "; ".join(f"{(x - t) / 1000:.1f} {e['what']}" + (f" {e.get('chosen', '')}" if e["what"] == "ground" else "") for x, e in r)[-420:])
F = [x for x in T if x[3] is not None and x[3] >= 1.5]; print("\nroots", len(T), "held median", md([x[1] for x in T if x[2] != "died"]), "| broken", len([1 for x in T if x[2] == "broken"]), md([x[1] for x in T if x[2] == "broken"]), "| how", dict(C.Counter(x[2] for x in T)))
print("damage on a broken tomb median", md([x[6] for x in T if x[2] == "broken"]), "dealers", md([x[7] for x in T if x[2] == "broken"]), "first hit", md([x[8] for x in T if x[8] is not None]))
for m in sorted({x[0] for x in T}): print(" ", m, sum(x[0] == m for x in T), "held", md([x[1] for x in T if x[0] == m]), dict(C.Counter(x[2] for x in T if x[0] == m)))
print("Pulverize hits", len(HIT), dict(C.Counter("held" if "held" == s else "never held" if s[0] == "n" else "free >= 1.5" if float(s[5:-2]) >= 1.5 else "free < 1.5" for _, s in HIT)))
print("freed 1.5 s or more before Pulverize:", len(F), "of them hit", sum(bool(x[5]) for x in F), "inside at the landing", sum(x[4] < 0 for x in F))
