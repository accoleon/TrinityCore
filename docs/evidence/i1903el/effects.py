#!/usr/bin/env python3
"""Every aura, damage, heal and cast id of the five reference players beside our bots' boss encounters.

Usage: effects.py REFERENCE.json CACHE_DIR SPELL_NAMES.json OURS.sqlite[:RUN,RUN] ... > table
Reference: the stored player_buffs plus the cached DamageDone / Healing / Casts event pages of the whole fight, per
minute of the fight. Ours: encounter_spell / encounter_aura of the archives, per minute present in the encounter.
Rows are grouped by spec; `kind` is aura (applications a minute, uptime %), damage, heal (hits a minute, median hit) or cast.
"""
import glob, gzip, json, re, sqlite3, statistics, sys
from collections import defaultdict

SPEC = {1: 268, 2: 103, 3: 264, 4: 71, 5: 260}
NAME = {268: "Brewmaster", 103: "Feral", 264: "Restoration Shaman", 71: "Arms", 260: "Outlaw"}
LABEL = {"Druid-Feral": 103, "Monk-Brewmaster": 268, "Shaman-Restoration": 264, "Warrior-Arms": 71, "Rogue-Outlaw": 260}

ref_json, cache, names_file, *ours = sys.argv[1:]
ref = json.load(open(ref_json))
names = {int(k): v for k, v in json.load(open(names_file)).items()}
minutes = ref["duration_s"] / 60
seen, events = set(), []
owner = {}
for path in glob.glob(cache + "/*.json.gz"):
    text = gzip.open(path, "rt").read()
    if "Rq8vjW6TXLaMwYPA" not in text[:2500]:
        continue
    doc = json.loads(text)
    report = (doc["data"].get("reportData") or {}).get("report") or {}
    master = report.get("masterData") or {}
    for a in master.get("actors") or []:
        if a.get("petOwner") in SPEC:
            owner[a["id"]] = a["petOwner"]
    for a in master.get("abilities") or []:
        names.setdefault(a["gameID"], a["name"])
    kind = re.search(r"dataType: (DamageDone|Healing|Casts)\b", doc["query"])
    if kind and "events" in report:
        for e in report["events"]["data"]:
            key = (e["timestamp"], e["type"], e.get("sourceID"), e.get("sourceInstance"), e.get("targetID"),
                   e.get("targetInstance"), e.get("abilityGameID"), e.get("amount"), e.get("packetID"))
            if key not in seen:
                seen.add(key)
                events.append(e)
R = defaultdict(lambda: {"n": 0, "amt": [], "crit": 0, "up": None})
for e in events:
    who = e.get("sourceID")
    who = who if who in SPEC else owner.get(who)
    if who is None:
        continue
    kind = {"damage": "damage", "heal": "heal", "cast": "cast"}.get(e["type"])
    if kind is None or (kind == "damage" and (e.get("targetID") in SPEC or e.get("targetID") in owner)):
        continue
    r = R[SPEC[who], kind, e.get("abilityGameID", 0) if e.get("abilityGameID") != 1 else 0]
    r["n"] += 1
    if kind != "cast":
        r["amt"].append(e.get("amount", 0) + e.get("absorbed", 0) + e.get("overkill", 0) + e.get("overheal", 0))
        r["crit"] += e.get("hitType") == 2
for label, table in ref["player_buffs"].items():
    for a in table["auras"]:
        names.setdefault(a["spell"], a["name"])
        r = R[LABEL[label.rsplit(" ", 1)[0]], "aura", a["spell"]]
        r["n"], r["up"] = a["applications"], a["uptime_pct"]

O = defaultdict(lambda: {"n": 0, "amt": 0, "crit": 0, "up": 0})
present = defaultdict(float)
for arg in ours:
    path, _, runs = arg.partition(":")
    db = sqlite3.connect(path)
    where = f" where e.run_id in ({runs})" if runs else ""
    specs = {}
    for enc, guid, spec, ms in db.execute("select p.encounter,p.guid,p.spec,p.present_ms from encounter_player p join encounter e on e.id=p.encounter" + where):
        specs[enc, guid] = spec
        present[spec] += ms / 60000
    for enc, guid, spell, kind, amount, over, absorbed, overheal, hits, crits in db.execute(
            "select encounter,guid,spell,kind,amount,overkill,absorbed,overheal,hits,crits from encounter_spell"):
        if (enc, guid) in specs:
            o = O[specs[enc, guid], kind, spell]
            o["n"] += hits
            o["amt"] += amount + over + absorbed + overheal
            o["crit"] += crits
    for enc, guid, spell, apps, up in db.execute("select encounter,guid,spell,applications+refreshes,uptime_ms from encounter_aura"):
        if (enc, guid) in specs:
            o = O[specs[enc, guid], "aura", spell]
            o["n"] += apps
            o["up"] += up / 60000

for spec in (103, 268, 264, 71, 260):
    m = present[spec]
    print(f"## {NAME[spec]}: reference {minutes:.1f} min, ours {m:.1f} min")
    for kind in ("aura", "damage", "heal", "cast"):
        rows = sorted({k[2] for k in list(R) + list(O) if k[0] == spec and k[1] == kind},
                      key=lambda s: -R[spec, kind, s]["n"])
        for s in rows:
            r, o = R[spec, kind, s], O[spec, kind, s]
            if not r["n"] and kind != "aura" and not o["n"]:
                continue
            line = f"{kind}\t{s}\t{names.get(s, 'Melee' if s == 0 else '?')}\t{r['n'] / minutes:.2f}\t{o['n'] / m:.2f}"
            if kind == "aura":
                line += f"\t{(r['up'] or 0):.1f}%\t{100 * o['up'] / m:.1f}%"
            elif kind != "cast":
                rn, on = r["n"], o["n"]
                line += f"\t{sum(r['amt']) / rn if rn else 0:.0f}\t{o['amt'] / on if on else 0:.0f}"
                line += f"\tcrit {100 * r['crit'] / rn if rn else 0:.0f}%/{100 * o['crit'] / on if on else 0:.0f}%"
            print(line)
