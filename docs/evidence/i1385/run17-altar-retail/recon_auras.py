# The Coiled Altar Intermission/Stage Three on retail raid finder: auras and casts on both bosses, health and maximum
# health samples around the Intermission start, heals on the bosses. Usage: recon_auras.py <fight index,...>
import sys, json
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
fights = json.load(open(Path(__file__).parent.parent / "run15-altar/retail/fights.json"))
B = {257911: "Zul'jan", 259854: "Malacrass"}
def ev(code, fid, t0, t1, dt, filt, hostility="Enemies", limit=400):
    q = ('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: %s, hostilityType: %s, includeResources: true, '
         'startTime: %d, endTime: %d, limit: %d, filterExpression: "%s") { data } } } }') % (code, fid, dt, hostility, t0, t1, limit, filt)
    return w.query(q)["reportData"]["report"]["events"]["data"]
for i in [int(x) for x in sys.argv[1].split(",")]:
    code, fid, s, e, size = fights[i]
    rep = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { phaseTransitions { id startTime } } masterData { abilities { gameID name } } } } }' % (code, fid))["reportData"]["report"]
    ph = {p["id"]: p["startTime"] for p in rep["fights"][0]["phaseTransitions"]}
    names = {a["gameID"]: a["name"] for a in rep["masterData"]["abilities"]}
    p2, p3, p4 = ph[2], ph[3], ph[4]
    print(f"== {code} {fid} size {size} P2 {(p2-s)/1000:.1f} P3 {(p3-s)/1000:.1f} P4 {(p4-s)/1000:.1f} end {(e-s)/1000:.1f}")
    for gid, nm in B.items():
        # every aura applied to or removed from the boss in the fight
        for x in ev(code, fid, s, e, "Buffs", f"target.id = {gid}"):
            if x["type"] in ("applybuff", "removebuff", "applydebuff", "removedebuff", "applybuffstack", "removebuffstack"):
                if x.get("abilityGameID") in (1304033, 1304032, 1304028, 1304498) or (p3 - 5000 <= x["timestamp"] <= p4 + 5000):
                    print(f"  aura {nm:9} t={(x['timestamp']-s)/1000:7.1f} {x['type']:15} {x.get('abilityGameID')} {names.get(x.get('abilityGameID'))}")
        # boss casts in the Intermission and the first 10 s of Stage Three
        for x in ev(code, fid, p3 - 3000, p4 + 10000, "Casts", f"source.id = {gid}"):
            if x["type"] in ("cast", "begincast"):
                print(f"  cast {nm:9} t={(x['timestamp']-s)/1000:7.1f} {x['type']:9} {x.get('abilityGameID')} {names.get(x.get('abilityGameID'))}")
        # heals on the boss: first and last tick, maximum health
        hs = [x for x in ev(code, fid, p3 - 3000, p4 + 3000, "Healing", f"target.id = {gid}", limit=1000) if x["type"] == "heal"]
        by = {}
        for x in hs:
            by.setdefault(x.get("abilityGameID"), []).append(x)
        for a, xs in by.items():
            tot = sum(x.get("amount", 0) + x.get("overheal", 0) for x in xs)
            f0, f1 = xs[0], xs[-1]
            print(f"  heal {nm:9} {a} {names.get(a)} ticks {len(xs)} total {tot/1e6:.1f}M first t={(f0['timestamp']-s)/1000:.1f} "
                  f"amt {f0.get('amount')} hp {f0.get('hitPoints')}/{f0.get('maxHitPoints')} last t={(f1['timestamp']-s)/1000:.1f} hp {f1.get('hitPoints')}/{f1.get('maxHitPoints')}")
        # max health before/after the Intermission start, from any event that carries the boss's resources
        for t0 in (p2 + 2000, p3 - 6000, p3 - 1000, p3, p3 + 1000, p3 + 3000, p3 + 5000):
            xs = ev(code, fid, t0, t0 + 1500, "DamageTaken", f"target.id = {gid}", limit=1) or ev(code, fid, t0, t0 + 1500, "Healing", f"target.id = {gid}", limit=1)
            for x in xs:
                print(f"  hp   {nm:9} t={(x['timestamp']-s)/1000:7.1f} {x.get('hitPoints')}/{x.get('maxHitPoints')} ({x['type']} {x.get('abilityGameID')})")
print("live", w.live)
