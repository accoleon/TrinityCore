"""Loads the boss windows of the stored runs: Sentinel of Winter (i1903dv pos) and Nalorakk (i1903dw ref)."""
import glob, json, os
EV = os.path.join(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime"), "evidence")
SENT = os.environ.get("SENT_DIR", EV + "/i1903dv/pos")
NAL = os.environ.get("NAL_DIR", EV + "/i1903ey/nal/ref")
def load(boss, lo=21, hi=25):
    """Yields (level, t0_ms, {player id: spec}, {actor id: name}, {kind: events}); time zero is the pull."""
    for f in sorted(glob.glob((SENT + "/pos_*.json") if boss == "sent" else (NAL + "/*.json"))):
        d = json.load(open(f))
        lvl = d.get("level") or d.get("key")
        if not lo <= lvl <= hi: continue
        names = {a["id"]: a.get("name") or a["subType"] for a in d["actors"]}
        spec = {a["id"]: a["subType"] for a in d["actors"] if a["type"] == "Player"}
        if boss == "sent":
            ev = {}
            for e in d["events"]: ev.setdefault(e["dt"], []).append(e)
            k = {"taken": ev.get("DamageTakenF", []), "pcast": ev.get("CastsF", []), "ecast": ev.get("CastsE", []), "deaths": ev.get("DeathsF", []),
                 "dispel": ev.get("DispelsF", []), "kick": ev.get("InterruptsF", []), "debuff": ev.get("DebuffsF", []), "done": ev.get("DamageDoneF", [])}
            t0 = d["t0_ms"]
        else:
            k = {"taken": d["taken"], "pcast": d["pcast"], "ecast": d["boss"], "deaths": d["deaths"], "heal": d["heal"]}
            t0 = min(e["timestamp"] for e in d["boss"] if e.get("abilityGameID") == 1242860 and e["type"] == "begincast") - 5000
        yield lvl, t0, spec, names, k, d
def tanks(taken, spec):
    """The player hit most by melee swings."""
    n = {}
    for e in taken:
        if e.get("abilityGameID") == 1: n[e["targetID"]] = n.get(e["targetID"], 0) + 1
    return max(n, key=n.get)
