"""logs.py: over every Den of Nalorakk log with a cached Holy Paladin: Greater Judgment's largest absorbs against the paladin's Word of Glory, critical share of the heals without a DefenseType, health before Lay on Hands.
uv run --with click python logs.py"""
import sys, os, re, glob, json, collections as C, statistics as st
from pathlib import Path
ROOT = "/home/accoleon/wowmidnight"; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903mj/readers")); sys.argv = ["x"]
import ref
import importlib.machinery, importlib.util
sys.path.insert(0, ROOT + "/tools/lib"); sys.path.insert(0, ROOT + "/tools/mplus-compare")
l = importlib.machinery.SourceFileLoader("mc", ROOT + "/tools/mplus-compare/mplus-compare"); m = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); sys.modules["mc"] = m; l.exec_module(m)
codes = sorted({re.sub(r"-(\d+)\.json$", r"#\1", f.split("den-of-nalorakk-")[1]) for f in glob.glob(ROOT + "/docs/reference/wcl/12825-*den-of-nalorakk-*.json")})
D0 = {85673: "WoG", 85222: "LoD", 441590: "Sacred Weapon", 447246: "Sacred Word", 447250: "Radiant Aura", 1310389: "Divine Guidance", 1305921: "Antivenom", 53652: "Beacon", 469435: "Selfless", 45470: "Death Strike", 434422: "Vampiric Strike"}
DR = C.defaultdict(lambda: [0, 0, set()])
for c in codes:
    try:
        r = m.resolve_ref(c, m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); pl = r.players(); H = list(r.events("Healing"))
    except (Exception, SystemExit) as x: print(c, "-", str(x)[:90]); continue
    for e in H:
        if e["type"] == "heal" and e.get("sourceID") in pl:
            k = (pl[e["sourceID"]]["spec"], e["abilityGameID"], bool(e.get("tick"))); DR[k][0] += 1; DR[k][1] += e.get("hitType") == 2; DR[k][2].add(c)
    for i, p in pl.items():
        if p["spec"] != "Paladin-Holy": continue
        gj = sorted(e["amount"] for e in H if e["type"] == "absorbed" and e.get("sourceID") == i and e["abilityGameID"] == 414019)
        w = [e.get("amount", 0) + e.get("overheal", 0) for e in H if e["type"] == "heal" and e["abilityGameID"] == 85673 and e.get("sourceID") == i and e.get("hitType") == 1]
        b = C.Counter(round(x / 1000) for x in gj).most_common(5)
        print(c, "GJ n", len(gj), "p50", gj[len(gj)//2] if gj else 0, "p80", gj[int(.8*len(gj))] if gj else 0, "modes k", b, "WoG", round(st.median(w)) if w else 0, "ratio p80", round(gj[int(.8*len(gj))] / st.median(w), 2) if gj and w else "")
        s = C.defaultdict(lambda: [0, 0])
        for e in H:
            if e["type"] == "heal" and e.get("sourceID") == i and e["abilityGameID"] in D0: s[e["abilityGameID"]][0] += 1; s[e["abilityGameID"]][1] += e.get("hitType") == 2
        print("   critical", {D0[k]: f"{100*v[1]/v[0]:.0f}% of {v[0]}" for k, v in s.items()}, "LoH before", [round(100 * (e["hitPoints"] - e["amount"]) / e["maxHitPoints"]) for e in H if e["type"] == "heal" and e["abilityGameID"] == 633 and e.get("sourceID") == i and e.get("maxHitPoints")])
json.dump([(k[0], k[1], k[2], v[0], v[1], len(v[2])) for k, v in DR.items() if v[0] >= 30], open("/home/accoleon/wowmidnight-runtime/evidence/i1903nd/work/allheals.json", "w"))
