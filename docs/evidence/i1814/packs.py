#!/usr/bin/env python3
"""Per raid finder Soulcoilers raid (one bot-name suffix each): every trash pack's first-to-last aggro spread, trash
alive or fighting when Nek'zali's encounter opens, the Nek'zali kill time / deaths / result, and the four-pack's fight
length. A pack member's aggro time is the first combat event of the raid's bots that names its guid (damage done to it,
damage taken from it, a bot's engage row naming it as its first opponent), or, where the build writes them, its
Group.pull.engaged row (the tick it first attacks a member); its kill is the raid's Group.pull.kill row for its spawn.
Usage: packs.py <bots-events.sqlite> <set>=<suffix,suffix,...> ..."""
import json, sqlite3, statistics, sys

PACKS = {
    "entrance-2": [99401728, 99401729],
    "assassin-6": [99401730, 99401731, 99401732, 99401733, 99401734, 99401735],
    "jugg-4": [99401736, 99401737, 99401738, 99401739],
    "x295-4": [99401741, 99401742, 99401743, 99401744],
    "x366-3": [99401746, 99401747, 99401748],
}
BASES = ["Doukrath", "Thaedrelx", "Flolarsiar", "Getelsith", "Hahorx", "Vlishougels", "Breltok", "Bezeik", "Reglae",
         "Briafaes", "Sithelrir", "Gedorzeix", "Kiatox", "Brebroularx", "Shasuhiath", "Tharmax", "Thaenor", "Zeflarm",
         "Batregler", "Saeleitou", "Bogil", "Keiheivlorl", "Serakrur", "Butei", "Mellezel"]

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)


def names(suffix):
    return [(b[:12 - len(suffix)] if len(b) + len(suffix) > 12 else b) + suffix for b in BASES]


def raid(suffix):
    ns = names(suffix)
    q = ",".join("?" * len(ns))
    guids = [r[0] for r in db.execute(f"select guid from bot where name in ({q})", ns)]
    gq = ",".join("?" * len(guids))
    kills = db.execute(f"select t, payload from event where guid in ({gq}) and subsystem='Group' and feature='pull' and type='kill'", guids).fetchall()
    inst = None
    spawn_guid, spawn_kill = {}, {}
    for t, p in kills:
        p = json.loads(p)
        inst = p.get("instance_id", inst)
        if p.get("spawn_id"):
            spawn_guid[p["spawn_id"]] = p["guid"]
            spawn_kill.setdefault(p["spawn_id"], t)
    enc = db.execute(f"select e.id, e.opened_ms, e.ended_ms, e.result from encounter e where e.encounter_id=3470 and e.id in "
                     f"(select encounter from encounter_player where name in ({q})) order by e.opened_ms", ns).fetchall()
    out = {"suffix": suffix, "instance": inst, "encounters": []}
    for eid, opened, ended, result in enc:
        deaths = db.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (eid,)).fetchone()[0]
        out["encounters"].append({"id": eid, "opened": opened, "kill_s": (ended - opened) / 1000 if ended else None,
                                  "result": result, "deaths": deaths})
    opened = next((e["opened"] for e in out["encounters"]), None)
    packs = {}
    for pack, spawns in PACKS.items():
        aggro = {}
        sources = set()
        for s in spawns:
            g = spawn_guid.get(s)
            if not g:
                continue
            row = db.execute(f"select min(t) from event where guid in ({gq}) and ((subsystem='Combat' and feature='damage') or "
                             f"(subsystem='Combat' and feature='rotation' and type='engage')) and payload like ?", (*guids, f"%{g}%")).fetchone()
            eng = db.execute(f"select min(t) from event where guid in ({gq}) and subsystem='Group' and feature='pull' and type='engaged' "
                             f"and json_extract(payload,'$.guid')=?", (*guids, g)).fetchone()
            if eng[0]:
                aggro[s] = eng[0]
                sources.add("engaged")
            elif row[0]:
                aggro[s] = row[0]
                sources.add("combat")
        if not aggro:
            packs[pack] = None
            continue
        first = min(aggro.values())
        last_kill = max(spawn_kill.get(s, 0) for s in spawns)
        packs[pack] = {
            "aggro_spread_s": (max(aggro.values()) - first) / 1000,
            "aggro_from": "+".join(sorted(sources)),
            "per_member_s": {s: round((aggro[s] - first) / 1000, 1) for s in aggro},
            "fight_s": (last_kill - first) / 1000 if last_kill else None,
            "killed": sum(1 for s in spawns if s in spawn_kill),
            "alive_at_open": [s for s in spawns if opened and (s not in spawn_kill or spawn_kill[s] > opened)],
            "last_kill_vs_open_s": (last_kill - opened) / 1000 if opened and last_kill else None,
        }
    out["packs"] = packs
    return out


for arg in sys.argv[2:]:
    name, sufs = arg.split("=")
    kills, overlaps, rows = [], 0, []
    print(f"== {name}")
    for s in sufs.split(","):
        r = raid(s)
        rows.append(r)
        e = r["encounters"]
        first = e[0] if e else None
        pre = [p for p in ("entrance-2", "assassin-6", "jugg-4") if r["packs"].get(p)]
        alive = {p: r["packs"][p]["alive_at_open"] for p in pre if r["packs"][p]["alive_at_open"]}
        overlaps += bool(alive)
        kill = next((x["kill_s"] for x in e if x["result"] == "kill"), None)
        if kill:
            kills.append(kill)
        print(f"raid {s} instance {r['instance']}: encounters " + "; ".join(
            f"#{x['id']} {x['result']} {x['kill_s'] and round(x['kill_s'], 1)} s deaths {x['deaths']}" for x in e))
        for p, v in r["packs"].items():
            if v:
                print(f"   {p:11s} aggro spread {v['aggro_spread_s']:5.1f} s ({v['aggro_from']}) {v['per_member_s']} fight {v['fight_s'] and round(v['fight_s'], 1)} s "
                      f"killed {v['killed']} alive at open {v['alive_at_open']} last kill vs open {v['last_kill_vs_open_s'] and round(v['last_kill_vs_open_s'], 1)} s")
    if kills:
        print(f"   Nek'zali kill median {statistics.median(kills):.1f} s, spread {min(kills):.1f}-{max(kills):.1f} (range {max(kills) - min(kills):.1f}), n {len(kills)}; "
              f"raids with trash alive at open {overlaps}/{len(rows)}")
    json.dump(rows, open(f"packs-{name}.json", "w"), indent=1)
