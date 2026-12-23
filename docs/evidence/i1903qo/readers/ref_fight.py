"""The logged +24 kill of the Sentinel (run 26968381) beside ours: length, boss damage by 30 s, damage taken a second by ability and member,
healing a second by healer and spell, the tank's rows.   uv run --with click python3 ref_fight.py TMPDIR"""
import sys, json, sqlite3, collections
sys.path.insert(0, sys.path[0] + "/../../i1903ny/readers")
import logs
T = sys.argv[1]
for r, k, ref in logs.runs((26968381,)):
    p = [x for x in ref.record["pulls"] if x["boss"].startswith("Sentinel")][0]; lo, hi = p["fight_start_s"], p["fight_end_s"]; L = hi - lo
    ac, ab = ref.master(); pl = ref.players()
    print("log length", round(L, 1), {i: (v.get("spec"), v.get("role")) for i, v in pl.items()})
    own = lambda i: i if i in pl else (ac.get(i) or {}).get("petOwner")
    ev = [e for e in ref.events("DamageDone", "Friendlies", lo, hi) if e["type"] == "damage"]
    by, dl = collections.Counter(), collections.Counter()
    for e in ev:
        g = (ac.get(e["targetID"]) or {}).get("gameID"); a = e.get("amount", 0) + e.get("absorbed", 0)
        if own(e.get("sourceID")) not in pl: continue
        t = (e["timestamp"] - ref.start_ms) / 1000 - lo
        by[(g, int(t // 30) * 30)] += a; dl[(pl[own(e["sourceID"])]["spec"], g)] += a
    for g in sorted({x for x, _ in by}): print("  done to", g, " ".join(f"{b}:{v / 1e6:.1f}M" for (x, b), v in sorted(by.items()) if x == g))
    print("  done a second", {f"{s}/{g}": round(v / L / 1000) for (s, g), v in dl.most_common(14)}, "all", round(sum(dl.values()) / L / 1000))
    tk = collections.defaultdict(lambda: [0, 0, 0]); 
    for e in ref.events("DamageTaken", "Friendlies", lo, hi):
        if e["type"] != "damage" or e["targetID"] not in pl: continue
        c = tk[(e["abilityGameID"], pl[e["targetID"]]["role"])]; c[0] += 1; c[1] += e.get("amount", 0); c[2] += e.get("absorbed", 0)
    print("  taken a second k (net/absorbed/hits):"); role = collections.Counter()
    for (s, ro), c in sorted(tk.items(), key=lambda z: -z[1][1] - z[1][2]):
        role[ro] += c[1] + c[2]
        if c[1] + c[2] > 1e6: print(f"    {s} {ab.get(s)} {ro}: {c[1] / L / 1000:.0f}/{c[2] / L / 1000:.0f}/{c[0]}")
    print("   ", {a: round(b / L / 1000) for a, b in role.items()}, "all", round(sum(role.values()) / L / 1000))
    hl, hs = collections.Counter(), collections.Counter()
    for e in ref.events("Healing", "Friendlies", lo, hi):
        o = own(e.get("sourceID"))
        if e["type"] in ("heal", "absorbed") and o in pl and e.get("targetID") in pl:
            hl[pl[o]["spec"]] += e.get("amount", 0); 
            if pl[o]["role"] == "healer": hs[ab.get(e["abilityGameID"], e["abilityGameID"])] += e.get("amount", 0)
    print("  healing k/s", {a: round(b / L / 1000) for a, b in hl.most_common()}, "\n  healer", {a: round(b / L / 1000) for a, b in hs.most_common(12)})
    cs = collections.Counter((pl[e["sourceID"]]["spec"], ab.get(e["abilityGameID"], e["abilityGameID"])) for e in ref.events("Casts", "Friendlies", lo, hi) if e["type"] == "cast" and e.get("sourceID") in pl)
    for s in sorted({a for a, _ in cs}): print("  casts", s, ", ".join(f"{n} {c}" for (a, n), c in cs.most_common() if a == s)[:900])
print("\nours, the +24 kills")
for f, run, eid in (("no", 3, 16), ("no", 3, 19), ("po", 2, 23), ("qf", 2, 23), ("qf", 2, 20), ("po", 2, 19)):
    db = sqlite3.connect(f"file:{T}/{f}.sqlite?mode=ro", uri=True)
    op, en, res = db.execute("select opened_ms,ended_ms,result from encounter where id=?", (eid,)).fetchone(); L = (en - op) / 1000
    pl = {g: ro for g, ro in db.execute("select guid,role from encounter_player where encounter=?", (eid,))}
    tk = collections.defaultdict(lambda: [0, 0, 0]); role = collections.Counter(); boss = 0; alld = 0
    for g, ty, p in db.execute("select guid,type,payload from event where run_id=? and t between ? and ? and guid in (%s) and feature='damage' and type in ('taken','done')" % ",".join(map(str, pl)), (run, op, en)):
        d = json.loads(p)
        if ty == "done":
            if d.get("target_entry"): alld += d["amount"]; boss += d["amount"] if d["target_entry"] == 244100 else 0
            continue
        c = tk[(d["spell"], pl[g])]; c[0] += 1; c[1] += d["damage"]; c[2] += d["absorbed"]; role[pl[g]] += d["damage"] + d["absorbed"]
    heal = {pl[g]: round(v / L / 1000) for g, v in db.execute("select guid,sum(amount-overheal) from encounter_spell where encounter=? and kind in ('heal','absorb') group by guid", (eid,))}
    print(f"{f} enc {eid} {res} {L:.0f} s boss {boss / L / 1000:.0f}k/s all {alld / L / 1000:.0f}k/s taken k/s { {a: round(b / L / 1000) for a, b in role.items()} } all {sum(role.values()) / L / 1000:.0f} heal+absorb {heal}")
    print("    " + "; ".join(f"{s} {ro} {c[1] / L / 1000:.0f}/{c[2] / L / 1000:.0f}/{c[0]}" for (s, ro), c in sorted(tk.items(), key=lambda z: -z[1][1] - z[1][2])[:14]))
