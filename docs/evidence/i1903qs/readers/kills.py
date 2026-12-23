"""Write the `--kills` file of mplus-compare accept: the boss pulls of the logged kills of the reference's group, times in seconds from
the pull, damage per ability and spec. usage: kills.py MPLUS_COMPARE RUNS.json OUT.json"""
import importlib.machinery, importlib.util, json, sys
l = importlib.machinery.SourceFileLoader("mc", sys.argv[1]); mc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mc", l)); l.exec_module(mc)
wc = mc.WclCache(mc.runtime_root() / "cache" / "warcraftlogs")
runs = json.load(open(sys.argv[2])); main = mc.resolve_ref(runs["reference"], wc); spells = mc.Spells(main.master()[1])
trash = {n for n, v in mc.ref_forces(main)[0].items() if v > 0}
def players(rf):
    for n, q in rf.pages.items():
        if "playerDetails(fightIDs: [%d])" % rf.fight in q and "dungeonPulls" in q:
            pd = wc.page(n)["data"]["reportData"]["report"]["playerDetails"]["data"]["playerDetails"]
            rf._players = {p["id"]: dict(name=None, cls=p["type"], spec=(p["type"] + "-" + p["specs"][0]["spec"]).replace(" ", "")) for lst in pd.values() for p in lst}
            for p in rf._players.values(): p["role"] = mc.wcllib.spec_role(p["spec"])
out = []
for r in runs["runs"]:
    rf = mc.resolve_ref(r, wc) if isinstance(r, str) else mc.RefFight(wc, r["code"], r["fight"], r["start"], r["end"], r["record"])
    if not isinstance(r, str): players(rf)
    bosses = []
    for p in rf.record["pulls"]:
        b = mc.ref_boss_data(rf, spells, p, trash)
        rnd = lambda t: round(t, 3)
        b.update(duration=rnd(b["duration"]), casters={k: sorted(v) for k, v in b["casters"].items()}, casts={k: [rnd(t) for t in v] for k, v in b["casts"].items()},
                 by_creature={k: {c: [rnd(t) for t in v] for c, v in d.items()} for k, d in b["by_creature"].items()},
                 damage={k: {s: [[rnd(t), a] for t, a in v] for s, v in d.items()} for k, d in b["damage"].items()})
        bosses.append(b)
    out.append({"label": rf.label, "level": rf.record["mythic_level"], "bosses": bosses})
json.dump({"kills": out}, open(sys.argv[3], "w"), separators=(",", ":")); print(len(out), "kills")
