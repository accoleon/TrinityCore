#!/usr/bin/env python3
"""Per ranged and healer bot in one encounter pull: ranged/healer stand walks by trigger (stand_walk), stand
move orders (encounter move why=ranged_stand|healer_stand, logged at most once a second, the earlier runs' count),
casts those orders stopped (move_interrupt, and cast_interrupted on the logged orders), releases, and the damage
taken from the fight's ground hazards. Usage: stand-moves.py SQLITE ENCOUNTER_ROW_ID"""
import json, sqlite3, sys
from collections import Counter, defaultdict

HAZARD_SPELLS = {1288554: "Latent Cultist", 1294933: "Slithering Flame", 1289855: "Hungering Pyre",
                 1307939: "Corpse Blight", 1294729: "Corpse Blight (Amani)", 1290390: "Soulcoil Well"}

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
eid = int(sys.argv[2])
opened, ended, name = db.execute("select opened_ms, ended_ms, name from encounter where id=?", (eid,)).fetchone()
RANGED_SPECS = {253: "BeastMastery", 254: "Marksmanship", 62: "Arcane", 63: "Fire", 64: "Frost", 102: "Balance",
                1467: "Devastation", 1473: "Augmentation", 258: "Shadow", 262: "Elemental", 265: "Affliction",
                266: "Demonology", 267: "Destruction", 1480: "Devourer"}
players = {g: (n, cls, spec, role, act / pres if pres else 0.0) for g, n, cls, spec, role, act, pres in db.execute(
    "select guid, name, class, spec, role, active_ms, present_ms from encounter_player where encounter=?", (eid,))}
rows = db.execute("select guid, type, feature, payload, t from event where t between ? and ? and subsystem='Combat'"
                  " and type in ('stand_walk','move_interrupt','move','stand_release') order by t", (opened, ended)).fetchall()
names = dict(db.execute("select guid, name from bot"))
per = defaultdict(lambda: {"kind": "", "walks": Counter(), "orders": 0, "orders_cut": 0, "stopped": 0,
                           "released": Counter(), "hazard_dmg": 0, "last": "", "stopped_by": Counter()})
for guid, typ, feat, payload, t in rows:
    p = json.loads(payload or "{}")
    if typ == "taken":
        continue
    if typ == "stand_walk":
        per[guid]["kind"] = p["kind"]
        per[guid]["walks"][p["trigger"]] += 1
        per[guid]["last"] = p["trigger"]
    elif typ == "move_interrupt" and p.get("why") in ("ranged_stand", "healer_stand"):
        per[guid]["stopped"] += 1
        per[guid]["stopped_by"][per[guid]["last"] or "none"] += 1
        per[guid]["kind"] = per[guid]["kind"] or p["why"].split("_")[0]
    elif typ == "move" and feat == "encounter" and p.get("why") in ("ranged_stand", "healer_stand"):
        per[guid]["orders"] += 1
        per[guid]["orders_cut"] += 1 if p.get("cast_interrupted") else 0
        per[guid]["kind"] = per[guid]["kind"] or p["why"].split("_")[0]
    elif typ == "stand_release":
        per[guid]["kind"] = per[guid]["kind"] or p["kind"]
        per[guid]["released"][p["why"]] += 1
print(f"encounter row {eid}: {name}, {(ended - opened) / 1000:.1f} s")
print(f"{'bot':14} {'spec':22} {'kind':7} {'active%':>7} {'walks':>5} {'orders':>6} {'stopped':>7} {'hazard_dmg':>10}  walks by trigger | releases")
tot = defaultdict(Counter)
for guid, spell, amount, absorbed in db.execute(
        "select guid, spell, amount, absorbed from encounter_spell where encounter=? and kind='taken'", (eid,)):
    if spell in HAZARD_SPELLS:
        per[guid]["hazard_dmg"] += int(amount) + int(absorbed)
for guid, (n, cls, spec, role, act) in players.items():
    if role == "healer":
        per[guid]["kind"] = per[guid]["kind"] or "healer"
    elif spec in RANGED_SPECS:
        per[guid]["kind"] = per[guid]["kind"] or "ranged"
for guid, d in sorted(per.items(), key=lambda kv: (kv[1]["kind"], names.get(kv[0], ""))):
    if not d["kind"] or guid not in players:
        continue
    k = d["kind"]
    n, cls, spec, role, act = players[guid]
    tot[k]["walks"] += sum(d["walks"].values()); tot[k]["orders"] += d["orders"]; tot[k]["stopped"] += d["stopped"]
    tot[k]["hazard_dmg"] += d["hazard_dmg"]; tot[k + " triggers"].update(d["walks"]); tot[k + " stopped_by"].update(d["stopped_by"])
    print(f"{n:14} {str(cls) + '/' + str(spec):22} {k:7} {100 * act:7.1f} {sum(d['walks'].values()):5} {d['orders']:6} {d['stopped']:7} {d['hazard_dmg']:10}  "
          f"{dict(d['walks'])} | {dict(d['released'])} | stopped by {dict(d['stopped_by'])}")
for k in ("ranged", "healer"):
    print(f"total {k}: walks {tot[k]['walks']}, orders {tot[k]['orders']}, stopped {tot[k]['stopped']}, hazard_dmg {tot[k]['hazard_dmg']}, triggers {dict(tot[k + ' triggers'])}, stopped by walk trigger {dict(tot[k + ' stopped_by'])}")
