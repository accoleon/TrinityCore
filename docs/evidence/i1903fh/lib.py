"""The boss windows fetch.py wrote: +21 to +25, both bosses. Times are seconds from the pull."""
import json, os
from collections import defaultdict
RAW = os.environ.get("REF_DIR", "/home/accoleon/wowmidnight-runtime/evidence/i1903fh/ref")
BOSS = {"sent": "Sentinel of Winter", "nal": "Nalorakk"}
class Fight:
    def __init__(s, boss, level):
        d = json.load(open(f"{RAW}/{boss}_{level}.json")); s.boss, s.level, s.ev = boss, level, d["ev"]; s.t0, s.t1 = d["t0"], d["t1"]
        s.len = (s.t1 - s.t0) / 1000; s.act = {a["id"]: a for a in d["actors"]}
        s.owner = {a["id"]: a["petOwner"] for a in d["actors"] if a.get("petOwner")}
        used = {e["targetID"] for e in s.ev["DamageTakenF"]} | {e.get("sourceID") for e in s.ev["CastsF"]}
        s.spec = {a["id"]: a["subType"] for a in d["actors"] if a["type"] == "Player" and a["id"] in used}
        if boss == "sent":      # the pull is 7.0 s before the first Glacial Torment's cast begins (../i1903dv)
            s.t0 = min(e["timestamp"] for e in s.ev["CastsE"] if e.get("abilityGameID") == 1235548 and e["type"] == "begincast") - 7000; s.len = (s.t1 - s.t0) / 1000
        n = defaultdict(int)
        for e in s.ev["DamageTakenF"]:
            if e.get("abilityGameID") == 1 and e["targetID"] in s.spec: n[e["targetID"]] += 1
        s.tank = max(n, key=n.get); h = defaultdict(int)
        for e in s.ev["HealingF"]:
            if e.get("sourceID") in s.spec and e.get("sourceID") != s.tank: h[e["sourceID"]] += e.get("amount", 0)
        s.healer = max(h, key=h.get)
    def t(s, e): return (e["timestamp"] - s.t0) / 1000
    def name(s, i): return s.act.get(i, {}).get("name") or str(i)
    def enemy(s, i): return s.act.get(i, {}).get("type") == "NPC"
    def who(s, i): return s.spec.get(i, "?") + ("*" if i == s.tank else "+" if i == s.healer else "")
    def src(s, i): return s.owner.get(i, i)
