"""fetch.py: Warcraft Logs fights of the season's eight dungeons with a Feral or an Outlaw, spread over the damage ranking, into the shared response
cache; the list with item level, key and talents goes to refs.json. Per fight: the player's own damage (with resources), casts, buffs and combatant info.
Picks per spec and dungeon at +21: ranks at 30% and 85% of the first ranking page; at +23: the rank at 60%. Feral's +21 page is the best 100 of more."""
import json, sys, time
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight"); sys.path.insert(0, str(ROOT / "tools/lib")); import wcl
W = wcl.GuardedWcl(ROOT.parent / "wowmidnight-runtime/cache/warcraftlogs", reserve=120, wait=True, log=lambda m: print(m, flush=True), offline="--offline" in sys.argv)
E = {12993: "Altar of Fangs", 12825: "Den of Nalorakk", 61762: "Kings' Rest", 12813: "Murder Row", 112521: "Ruby Life Pools", 61877: "Temple of Sethraliss", 12859: "The Blinding Vale", 12923: "Voidscar Arena"}
SPECS = (("Druid", "Feral"), ("Rogue", "Outlaw"))


def picks():
    out = []
    for br, qs in ((20, (.3,)), (20, (.85,)), (22, (.6,))):
        for enc in E:
            for sp in SPECS:
                q = '{ worldData { encounter(id: %d) { characterRankings(metric: dps, className: "%s", specName: "%s", bracket: %d, page: 1) } } }' % ((enc,) + sp + (br,))
                r = W.query(q)["worldData"]["encounter"]["characterRankings"]["rankings"]
                for f in qs:
                    x = r[int(f * len(r))] if len(r) > 1 or f == .3 else None
                    if x: out.append(dict(spec=sp[1], cls=sp[0], enc=enc, key=x["hardModeLevel"], rank=int(f * len(r)) + 1, of=len(r), dps=round(x["amount"]), code=x["report"]["code"], fight=x["report"]["fightID"], who=x["name"]))
    return out


def events(code, fight, kind, sid, a, b, res):
    t, out = a, []
    while t is not None and t < b:
        q = '{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], sourceID: %d, startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }' % (code, kind, fight, sid, t, b, ", includeResources: true" if res else "")
        d = W.query(q)["reportData"]["report"]["events"]; out += d["data"]; t = d["nextPageTimestamp"]
    return out


def load(p, light=False):
    """the pick with .fight record, player id, actors, damage, casts, buffs and combatant info"""
    q = '{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { id startTime endTime keystoneLevel friendlyPlayers averageItemLevel } masterData { actors { id gameID name type subType petOwner } } } } }' % (p["code"], p["fight"])
    r = W.query(q)["reportData"]["report"]; f = r["fights"][0]; actors = {a["id"]: a for a in r["masterData"]["actors"]}
    sid = [a for a, x in actors.items() if x["type"] == "Player" and x["name"] == p["who"] and x["subType"] == p["cls"] and a in f["friendlyPlayers"]]
    if len(sid) != 1: raise SystemExit(f"{p['code']}: player not unique")
    sid = sid[0]; a, b = int(f["startTime"]), int(f["endTime"]); g = (p["code"], p["fight"])
    return dict(p, fight_rec=f, sid=sid, actors=actors, info=events(*g, "CombatantInfo", sid, a, b, False), casts=events(*g, "Casts", sid, a, b, True), buffs=events(*g, "Buffs", sid, a, b, False), dmg=[] if light else events(*g, "DamageDone", sid, a, b, True))


if __name__ == "__main__":
    P = picks(); keep = []
    for i, p in enumerate(P):
        try: r = load(p)
        except (SystemExit, wcl.WclError) as e:
            if isinstance(e, wcl.BudgetExhausted): raise
            print("skip", p["spec"], E[p["enc"]], e, flush=True); continue
        ci = r["info"][0] if r["info"] else {}
        gear = [x for j, x in enumerate(ci.get("gear", [])) if x.get("id") and j not in (3, 18)]
        n = len(keep); keep.append({k: v for k, v in p.items() if k != "who"} | dict(sid=r["sid"], ilvl=round(sum(x["itemLevel"] for x in gear) / max(1, len(gear)), 1), agi=ci.get("agility"), haste=ci.get("hasteMelee"), crit=ci.get("critMelee"), mastery=ci.get("mastery"), vers=ci.get("versatilityDamageDone"), talents=ci.get("talentTree"), gear=[(x["id"], x["itemLevel"], x.get("temporaryEnchant"), x.get("permanentEnchant"), x.get("setID")) for x in gear], n_dmg=len(r["dmg"])))
        (Path(__file__).parent / "refs.json").write_text(json.dumps(keep, separators=(",", ":")))
        print(i, len(P), p["spec"], E[p["enc"]], p["key"], p["dps"], "ilvl", keep[-1]["ilvl"], "dmg events", len(r["dmg"]), "live", W.live, flush=True)
    print(W.points_line())
