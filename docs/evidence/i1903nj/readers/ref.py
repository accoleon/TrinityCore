"""ref.py: the reference run nMqTCFLx9XH31vG6#14 (raider.io 26968381, +24, 1822 s) in the form of mj.py: combat spans, tank speed, first hit and death of every route pull.
Times are fight seconds less 7.1 (the key's start). Needs i1903ky's units.json, spawns.tsv and guide."""
import sys, os, re, json, math, importlib.util, importlib.machinery, collections as C
ROOT = "/home/accoleon/wowmidnight"; KY = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903ky"); W = "/home/accoleon/wowmidnight-runtime/evidence/i1903ky/work"; OFF = 7.1
BOSS = {"The Hoardmonger": (237.3, 491.1), "Sentinel of Winter": None, "Nalorakk": None}
def way(kind="keystone/blood"):
    out = {}
    for l in open("/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide"):
        if m := re.match(rf"route {kind} (\d+) spawn ([\d,]+)", l):
            for sp in m[2].split(","): out[int(sp)] = int(m[1])
    return out
def pulls():
    a = sys.argv; sys.argv = ["m", W + "/units.json", KY + "/spawns.tsv", "/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide"]
    sys.path.insert(0, KY + "/readers"); import match as M; sys.argv = a
    p, _ = M.pair(M.units); w = way(); out = C.defaultdict(list)
    for i, u in enumerate(M.units):
        if i not in p and u["key"] != "318.10": continue
        sp = int(M.S[p[i][0]]["guid"]) if i in p else 11000557; r = w.get(11000594 if sp == 11000603 else sp)
        if r: out[r].append((min(x for x in (u["took"], u["dealt"]) if x is not None) - OFF, (u["death"] or 0) - OFF))
    return {r: (min(x[0] for x in v), max(x[1] for x in v), len(v)) for r, v in sorted(out.items())}
def fight():
    os.environ.setdefault("PYTHONDONTWRITEBYTECODE", "1"); sys.path.insert(0, ROOT + "/tools/lib"); sys.path.insert(0, ROOT + "/tools/mplus-compare")
    l = importlib.machinery.SourceFileLoader("mc", ROOT + "/tools/mplus-compare/mplus-compare"); s = importlib.util.spec_from_loader("mc", l); m = importlib.util.module_from_spec(s); sys.modules["mc"] = m; l.exec_module(m)
    from pathlib import Path
    r = m.resolve_ref("nMqTCFLx9XH31vG6#14", m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); return m, r
def dump(path):
    """fight() as one JSON of plain rows (actors by specialization, no names): done [t, spec, npc entry, instance key, spell, amount], taken [t, spec, npc entry, spell, amount, absorbed], casts [t, spec, spell],
    enemy [t, entry, spell, type], heal [t, spec, target spec, spell, amount], tank [[t, x, y]], death (npc) [t, entry]."""
    m, r = fight(); pl = r.players(); A, _ = r.master(); own = r.owner(); f = lambda e: round(r.fs(e["timestamp"]) - OFF, 3); sp = {i: p["spec"].split("-")[1] for i, p in pl.items()}
    who = lambda i: sp.get(i) or sp.get(own.get(i)); npc = lambda i: A.get(i, {}).get("gameID", 0) if A.get(i, {}).get("type") == "NPC" else 0; o = {}
    o["done"] = [[f(e), who(e["sourceID"]), npc(e["targetID"]), f'{e["targetID"]}.{e.get("targetInstance", 0)}', e["abilityGameID"], e.get("amount", 0) + e.get("absorbed", 0)] for e in r.events("DamageDone") if e["type"] == "damage" and who(e.get("sourceID")) and e.get("targetID") not in pl]
    o["taken"] = [[f(e), sp[e["targetID"]], npc(e.get("sourceID")), e["abilityGameID"], e.get("amount", 0), e.get("absorbed", 0), e.get("hitPoints"), e.get("maxHitPoints")] for e in r.events("DamageTaken") if e["type"] == "damage" and e.get("targetID") in pl]
    o["casts"] = [[f(e), sp[e["sourceID"]], e["abilityGameID"]] for e in r.events("Casts") if e["type"] == "cast" and e.get("sourceID") in pl]
    o["enemy"] = [[f(e), npc(e.get("sourceID")), e["abilityGameID"], e["type"]] for e in r.events("Casts", "Enemies")]
    o["heal"] = [[f(e), who(e.get("sourceID")), sp.get(e.get("targetID")), e["abilityGameID"], e.get("amount", 0), e["type"] == "absorbed"] for e in r.events("Healing") if e["type"] in ("heal", "absorbed") and who(e.get("sourceID"))]
    tank = next(i for i, p in pl.items() if p["role"] == "tank"); o["tank"] = [[round(v[0] - OFF, 2), v[2], -v[1]] for v in r.positions()[f"{tank}.0"]]
    o["npcdeath"] = [[f(e), npc(e.get("targetID"))] for e in r.events("Deaths", "Enemies") if e["type"] == "death"]; json.dump(o, open(path, "w")); print({k: len(v) for k, v in o.items()})
if __name__ == "__main__":
    if len(sys.argv) > 1: dump(sys.argv[1])
    else:
        for r, v in pulls().items(): print(r, *(round(x) for x in v))
