"""first_logs.py OUT: per stored log and boss, second 0 = the first blow of a player on the boss: swings of any creature and of the boss on members that are not the tank in seconds 0 to 10, the boss's first swing on the tank, the tank's first blow;
all casts of the players from 3 s before to 6 s after (OUT.jsonl); every other swing on such a member in the key."""
import sys, json, os, importlib.machinery, importlib.util
sys.dont_write_bytecode = True
ROOT = "/home/accoleon/wowmidnight/tools/mplus-compare"; sys.path.insert(0, ROOT)
ld = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/mplus-compare"); sp = importlib.util.spec_from_loader("mplus_compare", ld)
MC = importlib.util.module_from_spec(sp); sys.modules["mplus_compare"] = MC; ld.exec_module(MC)
D = "/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk"
cache = MC.WclCache(MC.runtime_root() / "cache" / "warcraftlogs")
B = {241812: "Hoardmonger", 244100: "Sentinel", 246404: "Nalorakk"}
out = open(sys.argv[1], "w"); pulls = 0; tb = ts = 0
for i in sorted(p[:-5] for p in os.listdir(D) if p[:-5].isdigit()):
    try:
        r = MC.resolve_ref(i, cache); pl = r.players(); act, ab = r.master(); own = r.owner()
        tanks = r.by_role("tank"); tk = tanks[0]
        dd = r.events("DamageDone", "Friendlies", check=False); dt = r.events("DamageTaken", "Friendlies", check=False); ca = r.events("Casts", "Friendlies", check=False)
        gid = lambda a: act.get(a, {}).get("gameID")
        sw = [(r.fs(e["timestamp"]), gid(e.get("sourceID")), e["targetID"], e.get("amount") or 0, e.get("hitType")) for e in dt if e.get("abilityGameID") == 1 and e.get("targetID") in pl and e.get("sourceID") not in pl]
        oth = [s for s in sw if s[2] not in tanks]; line = [f"{i} +{r.record['mythic_level']} {pl[tk]['spec']}: swings on others in the key {len(oth)}"]
        cc = r.record.get("clear_time_ms", 0) / 1000
        for b, name in B.items():
            t0 = [(r.fs(e["timestamp"]), own.get(e.get("sourceID"), e.get("sourceID"))) for e in dd if gid(e.get("targetID")) == b]
            if not t0: continue
            z = t0[0][0]; pulls += 1
            f = [s for s in oth if z-1 <= s[0] <= z+10]; fb = [s for s in f if s[1] == b]; tb += len(fb); ts += len(f)
            tf = next((t for t, g in t0 if g == tk), None); bs = next((s[0] for s in sw if s[1] == b), None); bt = next((s[0] for s in sw if s[1] == b and s[2] in tanks), None)
            line.append(f"  {name}: first blow {pl.get(t0[0][1],{}).get('spec')}, tank's +{(tf or 0)-z:.1f}, boss's first swing {f'{bs-z:+.1f}' if bs else None}, on the tank {f'{bt-z:+.1f}' if bt else None}; swings on others 0-10 s: {len(f)}, of the boss {len(fb)} {[(round(s[0]-z,1), gid and s[1], pl[s[2]]['spec'], s[3]) for s in f]}")
            for e in ca:
                t = r.fs(e["timestamp"]) - z
                if e["type"] == "cast" and e.get("sourceID") in pl and -3 <= t <= 6 and e["abilityGameID"] != 1:
                    out.write(json.dumps(dict(run=i, boss=name, t=round(t, 2), spec=pl[e["sourceID"]]["spec"], role=pl[e["sourceID"]]["role"], spell=e["abilityGameID"], name=ab.get(e["abilityGameID"]), on=pl.get(e.get("targetID"), {}).get("spec") or act.get(e.get("targetID"), {}).get("name"))) + "\n")
        print("\n".join(line))
        c = {}
        for s in oth: c[s[1]] = c.get(s[1], 0) + 1
        print("   by creature:", c)
    except (Exception, SystemExit) as x: print(i, "not read", type(x).__name__, str(x)[:100])
print("boss pulls", pulls, "swings on others in 0-10 s", ts, "of the boss", tb)
