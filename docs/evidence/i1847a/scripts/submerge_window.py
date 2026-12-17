#!/usr/bin/env python3
"""Per Twin Fangs pull (DungeonEncounter 3421): kill time, deaths (time, spell), and the damage the players took from
162.5 to 190 s per ability, with Submerge 1308556 + Noxious Slick 1309471 per raid member, against the retail raid
finder fights (submerge_damage.py's JSON). Damage = damage + absorbed of the bots' `taken` events (retail: amount + absorbed).

Usage: submerge_window.py <bots-events.sqlite> --encounters 1,2,... [--retail retail-window.json] [--json out.json]
"""
import argparse, json, sqlite3, collections, statistics as st

SUB = (1308556, 1309471)
LO, HI = 162500, 190000


def retail(path):
    rows = []
    for f in json.load(open(path)):
        per = collections.Counter()
        for e in f["damage"]:
            if e["ability"] in SUB and LO / 1000 <= e["t"] < HI / 1000:
                per[e["target"]] += e["amount"] + e["absorbed"]
        deaths = [d for d in f["deaths"] if d["killer"] in SUB and LO / 1000 <= d["t"] < HI / 1000]
        rows.append({"fight": f"{f['code']}#{f['fight']}", "size": f["size"], "per_player": sum(per.values()) / f["size"],
                     "max_player": max(per.values(), default=0), "victims": len(per), "deaths": len(deaths)})
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db"); ap.add_argument("--encounters", required=True); ap.add_argument("--retail"); ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    out = []
    for n in [int(x) for x in a.encounters.split(",")]:
        eid, inst, o, e, res, size = con.execute("select encounter_id, instance_id, opened_ms, ended_ms, result, group_size from encounter where id=?", (n,)).fetchone()
        names = dict(con.execute("select guid, name from encounter_player where encounter=?", (n,)).fetchall())
        deaths = [(round((t - o) / 1000, 1), names.get(g, g), sp, k) for g, t, sp, k in
                  con.execute("select guid, t_ms, spell, killer_name from encounter_death where encounter=? order by t_ms", (n,))]
        agg = collections.defaultdict(lambda: [0, 0, set(), 0, ""])
        per = collections.Counter()
        for g, t, p in con.execute("select v.guid, v.t, v.payload from event v join encounter_player p on p.guid=v.guid and p.encounter=? "
                                   "where v.t between ? and ? and v.type='taken'", (n, o + LO, min(e, o + HI))):
            d = json.loads(p); sp = d.get("spell", 0); amt = d.get("damage", 0) + d.get("absorbed", 0)
            r = agg[sp]; r[0] += amt; r[1] += 1; r[2].add(g); r[3] = max(r[3], amt); r[4] = d.get("source", "")
            if sp in SUB:
                per[g] += amt
        nplayers = len(names) or size
        row = {"encounter": n, "instance": inst, "result": res, "kill_s": round((e - o) / 1000, 1), "reached_submerge": e - o >= LO,
               "players": nplayers, "deaths": deaths, "submerge_deaths": [d for d in deaths if d[2] in SUB],
               "submerge_per_player": sum(per.values()) / nplayers, "submerge_max_player": max(per.values(), default=0),
               "submerge_victims": len(per),
               "window": [{"spell": k, "source": v[4], "total": v[0], "hits": v[1], "victims": len(v[2]), "max": v[3]} for k, v in sorted(agg.items(), key=lambda kv: -kv[1][0])]}
        out.append(row)
        print(f"== encounter {n} (instance {inst}) {res} {row['kill_s']} s, reached 162.5 s: {row['reached_submerge']}, players {nplayers}")
        print(f"  deaths {len(deaths)}: " + "; ".join(f"{t} s {who} by {sp} ({k})" for t, who, sp, k in deaths))
        print(f"  Submerge+Noxious Slick 162.5-190 s: per raid member {row['submerge_per_player']:.0f}, max one player {row['submerge_max_player']}, victims {len(per)}, deaths {len(row['submerge_deaths'])}")
        for w in row["window"][:10]:
            print(f"    {w['spell']:>8} {w['source'][:18]:18} total {w['total']:>10} hits {w['hits']:>4} victims {w['victims']:>2} max {w['max']}")
    reached = [r for r in out if r["reached_submerge"]]
    if reached:
        pp = [r["submerge_per_player"] for r in reached]
        print(f"pooled ({len(reached)} pulls reaching 162.5 s): Submerge+Slick per raid member median {st.median(pp):.0f} worst {max(pp):.0f}; "
              f"Submerge deaths {sum(len(r['submerge_deaths']) for r in reached)}; deaths {sum(len(r['deaths']) for r in reached)}; "
              f"kill median {st.median([r['kill_s'] for r in reached])} s")
    if a.retail:
        rr = retail(a.retail)
        pp = [r["per_player"] for r in rr]
        for r in rr:
            print(f"  retail {r['fight']}: per raid member {r['per_player']:.0f}, max one player {r['max_player']}, victims {r['victims']}, deaths {r['deaths']}")
        print(f"retail ({len(rr)} raid finder fights, all past 190 s): per raid member median {st.median(pp):.0f} mean {st.mean(pp):.0f} range {min(pp):.0f}-{max(pp):.0f}; "
              f"Submerge/Slick deaths {sum(r['deaths'] for r in rr)}")
        if reached:
            print(f"ratio ours/retail (median per raid member): {st.median([r['submerge_per_player'] for r in reached]) / st.median(pp):.2f}")
    if a.json:
        json.dump({"pulls": out, "retail": retail(a.retail) if a.retail else None}, open(a.json, "w"), indent=1)


main()
