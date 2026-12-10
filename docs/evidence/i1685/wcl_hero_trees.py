"""Hero tree per spec on one encounter (retail raid finder): for the first N ranked players of each spec, the hero subtree
their combatant talent tree spends nodes in (TraitNode.TraitSubTreeID from the client data).
usage: python3 -I wcl_hero_trees.py <node-subtree.txt> <subtree-names.txt> <encounter id> <n> <Class:Spec:metric> ..."""
import sys, collections
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
node_sub = dict(tuple(map(int, l.split())) for l in open(sys.argv[1]))
names = {int(l.split(' ', 1)[0]): l.split(' ', 1)[1].strip() for l in open(sys.argv[2])}
EID, N = int(sys.argv[3]), int(sys.argv[4])
for arg in sys.argv[5:]:
    cls, spec, metric = arg.split(':')
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: 1, metric: %s, className: "%s", specName: "%s", page: 1) } } }'
                 % (EID, metric, cls, spec))["worldData"]["encounter"]["characterRankings"]
    count = collections.Counter(); seen = 0
    for r in cr.get("rankings", [])[:N]:
        code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
        pd = w.query('{ reportData { report(code: "%s") { playerDetails(fightIDs: [%d], includeCombatantInfo: true) } } }' % (code, fid))
        details = pd["reportData"]["report"]["playerDetails"]["data"]["playerDetails"]
        for role in details.values():
            for p in role:
                if p.get("name") != name: continue
                tree = (p.get("combatantInfo") or {}).get("talentTree") or []
                subs = collections.Counter(node_sub[t["nodeID"]] for t in tree if t.get("nodeID") in node_sub)
                hero = [s for s in subs if names.get(s, '') not in ('', 'null') and subs[s] >= 3]
                count[names.get(hero[0], hero[0]) if len(hero) == 1 else f"unclear {dict(subs)}"] += 1; seen += 1
    print(f"{cls}-{spec}: {seen} players: " + ", ".join(f"{k} {v}" for k, v in count.most_common()))
