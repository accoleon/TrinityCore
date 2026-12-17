#!/usr/bin/env python3
"""Per raid of a wave staged from 3470-raid-finder-nekzali.stage with --suffix: the first-gather tables (the
`Group.run.conjure` placed / took / no_item / waited rows, which members took and when, relative to the run's
`Group.run.sync` over row), the healers' mana at every pull start (`Group.pull.pull` pulling rows: the row's
healer_mana_min, and each healer's last rotation `cast_verified` power_before in the 20 s before the pull against the
bot's mana_max from its `Encounter.pull.power` rows), trash pulls started with a healer under 50 %, deaths and the boss
encounters (result, kill time).

usage: gather_mana.py <bots-events.sqlite> <label> --suffixes pa,pb,... [--run-id N] [--json OUT]"""
import argparse
import json
import sqlite3
import statistics
import sys

HEALERS = ["Flolarsiar", "Hahorx", "Breltok", "Bezeik", "Reglae", "Getelsith", "Vlishougels"]
BOSSES = {3470: "Nek'zali", 3421: "Twin Fangs"}


def cut(base, sfx):
    return (base[: 12 - len(sfx)]) + sfx


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("label")
    ap.add_argument("--suffixes", required=True)
    ap.add_argument("--run-id", type=int)
    ap.add_argument("--json")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    db.row_factory = sqlite3.Row
    q = lambda sql, args=(): db.execute(sql, args).fetchall()
    run_id = a.run_id or q("SELECT max(run_id) r FROM run")[0]["r"]
    names = {r["name"]: r["guid"] for r in q("SELECT guid, name FROM bot")}
    gname = {v: k for k, v in names.items()}
    out = []
    agg = dict(trash=[], boss=[], trash_under50=0, trash_pulls=0)
    for s in a.suffixes.split(","):
        tank = names.get(cut("Thaedrelx", s))
        if not tank:
            continue
        over = q("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='run' AND type='sync' AND "
                 "json_extract(payload,'$.result')='over' ORDER BY t LIMIT 1", (run_id, tank))
        if not over:
            continue
        t0 = over[0]["t"]
        inst = json.loads(over[0]["payload"])["instance_id"]
        healers = {cut(h, s): names.get(cut(h, s)) for h in HEALERS}
        hg = {g: n for n, g in healers.items() if g}
        conj = q("SELECT id, t, guid, payload FROM event WHERE run_id=? AND feature='run' AND type='conjure' AND "
                 "json_extract(payload,'$.instance_id')=? ORDER BY t, id", (run_id, inst))
        placed, took, noitem, waited = [], [], [], []
        for r in conj:
            p = json.loads(r["payload"])
            who = gname.get(r["guid"], "?")
            rec = dict(id=r["id"], dt_s=round((r["t"] - t0) / 1000, 2), who=who, owner=p.get("owner"))
            {"placed": placed, "took": took, "no_item": noitem, "waited": waited}.get(p["result"], []).append(
                dict(rec, pending=p.get("pending")) if p["result"] == "waited" else rec)
        first_pull = q("SELECT t FROM event WHERE run_id=? AND feature='pull' AND type='pull' AND "
                       "json_extract(payload,'$.instance_id')=? AND json_extract(payload,'$.result')='pulling' ORDER BY t LIMIT 1",
                       (run_id, inst))
        fp = first_pull[0]["t"] if first_pull else None
        took_first = [x for x in took if fp is None or x["dt_s"] * 1000 + t0 < fp]
        healers_took = sorted({x["who"] for x in took_first if x["who"] in healers})
        # mana max per healer
        mmax = {}
        for g in hg:
            for r in q("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='stats' LIMIT 5", (run_id, g)):
                d = json.loads(r["payload"])
                if d.get("mana_max"):
                    mmax[g] = d["mana_max"]
        encs = q("SELECT * FROM encounter WHERE run_id=? AND instance_id=? ORDER BY opened_ms", (run_id, inst))
        pulls = []
        boss_pull = {}
        for e in encs:
            if e["encounter_id"] in BOSSES:
                bp = q("SELECT id FROM event WHERE run_id=? AND feature='pull' AND type='pull' AND json_extract(payload,'$.instance_id')=? "
                       "AND json_extract(payload,'$.result')='pulling' AND t <= ? ORDER BY t DESC LIMIT 1", (run_id, inst, e["opened_ms"] + 2000))
                if bp:
                    boss_pull[bp[0]["id"]] = BOSSES[e["encounter_id"]]
        for r in q("SELECT id, t, payload FROM event WHERE run_id=? AND feature='pull' AND type='pull' AND "
                   "json_extract(payload,'$.instance_id')=? AND json_extract(payload,'$.result')='pulling' ORDER BY t", (run_id, inst)):
            p = json.loads(r["payload"])
            boss = boss_pull.get(r["id"])
            per = {}
            for g, n in hg.items():
                rd = q("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND type='cast_verified' AND t BETWEEN ? AND ? "
                       "ORDER BY t DESC LIMIT 1", (run_id, g, r["t"] - 20000, r["t"]))
                if rd and g in mmax:
                    d = json.loads(rd[0]["payload"])
                    if d.get("power_before") is not None and d["power_before"] >= 0:
                        per[n] = round(100 * d["power_before"] / mmax[g], 1)
            pulls.append(dict(id=r["id"], dt_s=round((r["t"] - t0) / 1000, 1), pull_n=p.get("pull_n"), name=p.get("name"),
                              boss=boss, healer_mana_min=round(p.get("healer_mana_min", -1), 1),
                              min_name=p.get("healer_mana_min_name"), healer_median=round(statistics.median(per.values()), 1) if per else None,
                              gate=p.get("healer_gate")))
        deaths = q("SELECT COUNT(*) n FROM event WHERE run_id=? AND feature='death' AND type='died' AND "
                   "guid IN (SELECT guid FROM bot WHERE name LIKE ?)", (run_id, "%" + s))[0]["n"]
        wipes = q("SELECT COUNT(*) n FROM event WHERE run_id=? AND subsystem='Group' AND type LIKE '%wipe%' AND "
                  "json_extract(payload,'$.instance_id')=?", (run_id, inst))[0]["n"]
        bosses = [dict(enc=e["id"], boss=BOSSES.get(e["encounter_id"], e["name"]), result=e["result"],
                       seconds=round((e["ended_ms"] - e["opened_ms"]) / 1000, 1),
                       deaths=q("SELECT COUNT(*) n FROM encounter_death WHERE encounter=?", (e["id"],))[0]["n"]) for e in encs]
        row = dict(raid=s, instance=inst, placed=placed, took_first_gather=len(took_first), took=took, no_item=noitem,
                   waited=waited, deaths=deaths, wipe_rows=wipes, healers_took=healers_took, healers=sorted(healers), pulls=pulls, encounters=bosses)
        out.append(row)
        for pl in pulls:
            if pl["boss"]:
                agg["boss"].append(pl["healer_mana_min"])
            else:
                agg["trash"].append(pl["healer_mana_min"])
                agg["trash_pulls"] += 1
                if pl["healer_mana_min"] < 50:
                    agg["trash_under50"] += 1

    print(f"# {a.label} (run {run_id}): {len(out)} raid(s)")
    for r in out:
        tk = r["took_first_gather"]
        print(f"## raid {r['raid']} (instance {r['instance']}): tables placed {len(r['placed'])} "
              f"({', '.join(f'{x['who']} +{x['dt_s']}s #{x['id']}' for x in r['placed'])}); took at the first gather {tk} rows; "
              f"healers took {len(r['healers_took'])}/{len(r['healers'])} [{', '.join(r['healers_took'])}]")
        if r["took"]:
            print(f"   took rows #{r['took'][0]['id']}..#{r['took'][-1]['id']} at +{r['took'][0]['dt_s']}..+{r['took'][-1]['dt_s']} s")
        for x in r["no_item"]:
            print(f"   no_item #{x['id']} +{x['dt_s']} s {x['who']} (table of {x['owner']})")
        for x in r["waited"]:
            print(f"   waited #{x['id']} +{x['dt_s']} s: {x['pending']}")
        for pl in r["pulls"]:
            print(f"   pull {pl['pull_n']} +{pl['dt_s']} s {'BOSS ' + pl['boss'] if pl['boss'] else 'trash'} {pl['name']}: healer min "
                  f"{pl['healer_mana_min']} % ({pl['min_name']}), median {pl['healer_median']} %, gate {pl['gate']} #{pl['id']}")
        print(f"   deaths (Combat.death died, whole run) {r['deaths']}; wipe rows {r['wipe_rows']}")
        for e in r["encounters"]:
            print(f"   encounter {e['enc']} {e['boss']}: {e['result']} {e['seconds']} s, deaths {e['deaths']}")
    t, b = agg["trash"], agg["boss"]
    if t:
        print(f"## trash pulls: {len(t)}; healer min at pull start: min {min(t):.1f} %, median {statistics.median(t):.1f} %; "
              f"started with a healer under 50 %: {agg['trash_under50']}")
    if b:
        print(f"## boss pulls: {len(b)}; healer min at pull start: min {min(b):.1f} %, median {statistics.median(b):.1f} %")
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


if __name__ == "__main__":
    sys.exit(main())
