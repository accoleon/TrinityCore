# Damage Zul'jan and Malacrass deal during the Intermission (does the raised Zul'jan swing?), and damage players deal to
# Malacrass under Deathguard. Usage: recon_vessel.py <fight index,...>
import sys, json, collections
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
fights = json.load(open(Path(__file__).parent.parent / "run15-altar/retail/fights.json"))
for i in [int(x) for x in sys.argv[1].split(",")]:
    code, fid, s, e, size = fights[i]
    rep = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { phaseTransitions { id startTime } } } } }' % (code, fid))["reportData"]["report"]
    ph = {p["id"]: p["startTime"] for p in rep["fights"][0]["phaseTransitions"]}
    p3, p4 = ph[3], ph[4]
    for gid, nm in ((257911, "Zul'jan"), (259854, "Malacrass")):
        q = ('{ reportData { report(code: "%s") { events(fightIDs: [%d], dataType: DamageDone, hostilityType: Enemies, startTime: %d, endTime: %d, '
             'limit: 2000, filterExpression: "source.id = %d") { data } } } }') % (code, fid, p3, p4, gid)
        c = collections.Counter()
        for x in w.query(q)["reportData"]["report"]["events"]["data"]:
            if x["type"] == "damage":
                c[x.get("abilityGameID")] += x.get("amount", 0)
        print(f"{code} {fid} Intermission {(p4 - p3) / 1000:.1f} s: {nm} deals", {k: round(v / 1e6, 2) for k, v in c.most_common(6)})
print("live", w.live)
