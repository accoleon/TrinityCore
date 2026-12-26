"""All casts of all five from 5 s before to 8 s after each first touch of an Echo (touches within 13 s of the same member count as one):
casts.py --logs logs.pkl | casts.py DIR... The number is the second from the touch; > names the target when it is another member."""
import sys, pickle, sqlite3, re, json, collections as C
SP = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety"}
def show(head, who, ev):
    print(head)
    for s in sorted(ev, key=lambda s: s != who):
        print("   %s%-12s %s" % ("*" if s == who else " ", s, " ".join("%+.1f %s;" % x for x in sorted(ev[s]))))
if sys.argv[1] == "--logs":
    for rid, r in pickle.load(open(sys.argv[2], "rb")).items():
        ev, pl = r["ev"], r["pl"]; ab = r.get("ab") or {}; last = {}
        nm = lambda e: (e.get("ability") or {}).get("name") or ab.get(e.get("abilityGameID")) or str(e.get("abilityGameID"))
        ms = sorted({e["timestamp"] for e in ev["Casts", "Enemies"] if e.get("abilityGameID") == 1242860})
        if not ms: continue
        st = ms[-1]
        for t in reversed(ms):
            if st - t > 90000: break
            st = t
        for a in ev["Debuffs", "Friendlies"]:
            if a.get("abilityGameID") != 1255577 or a["type"] not in ("applydebuff", "applydebuffstack") or a["timestamp"] < st - 9000 or a["targetID"] not in pl: continue
            t, w = a["timestamp"], a["targetID"]
            if t - last.get(w, -1e9) < 13000: continue
            last[w] = t; out = C.defaultdict(list)
            for e in ev["Casts", "Friendlies"]:
                if e["type"] == "cast" and e.get("sourceID") in pl and -5000 <= e["timestamp"] - t <= 8000:
                    q = e.get("targetID"); out[pl[e["sourceID"]][2]].append(((e["timestamp"] - t) / 1000, nm(e) + (">" + pl[q][2] if q in pl and q != e["sourceID"] else "")))
            show("%s +%d, %.1f s, %s" % (rid, r["lv"], (t - st + 9000) / 1000, pl[w][2]), pl[w][2], out)
else:
    for d in sys.argv[1:]:
        c = sqlite3.connect(f"file:{d}/set.sqlite?mode=ro", uri=True)
        for run, inst, op, en in c.execute("select run_id,instance_id,opened_ms,ended_ms from encounter where encounter_id=3209 order by opened_ms").fetchall():
            k = c.execute("select id from keystone_run where run_id=? and instance_id=?", (run, inst)).fetchone()[0]
            mem = {g: (n, SP.get(s, str(s))) for g, n, s in c.execute("select guid,name,spec from keystone_member where keystone_run=?", (k,))}; by = {v[0]: v[1] for v in mem.values()}; last = {}
            for g in mem:
                for t, in c.execute("select t from damage_taken where guid=? and spell=1255577 and t between ? and ? order by t", (g, op, en)).fetchall():
                    new = t - last.get(g, -1e9) >= 13000
                    if not new: continue
                    last[g] = t; out = C.defaultdict(list)
                    for q in mem:
                        for u, p in c.execute("select t,payload from event_row where guid=? and t between ? and ? and (feature='rotation' and type='cast_verified' or type='move_ability')", (q, t - 5000, t + 8000)):
                            j = json.loads(p); n = j.get("spell_name") or j.get("name") or str(j.get("spell")); tg = by.get(j.get("target_name"))
                            if "result" in j and j["result"] not in ("ok", "cast"): continue
                            out[mem[q][1]].append(((u - t) / 1000, n + (">" + tg if tg and tg != mem[q][1] else "")))
                    show("%s i%s, %.1f s, %s" % (d.split("/")[-1], inst, (t - op) / 1000, mem[g][1]), mem[g][1], out)
