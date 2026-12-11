#!/usr/bin/env python3
"""Per-hit non-critical median of the Devourer's abilities on the boss: ours against the reference kill.

usage: perhit.py <slice> <encounter id> <bot name> [<ref events json>]

Ours: the slice's spellhit events (Bot.Debug.SpellHits) of the bot on Nek'zali inside the encounter window, crit flag
from the event. Reference: wcl-ref events 3470 --type damage --json (amount carries no hit type: a hit above 1.6x the
ability's 25th percentile is counted a critical strike).
"""
import json
import sqlite3
import statistics
import subprocess
import sys

ROOT = "/home/accoleon/wowmidnight"
ABILITIES = [
    (1213649, "Void Ray tick"),
    (1214595, "Void Ray form tick"),
    (473662, "Consume"),
    (1225823, "Reap"),
    (1217610, "Devour"),
    (1245414, "Voidblade"),
    (1245455, "Cull"),
    (1246169, "The Hunt impact"),
    (1246168, "The Hunt DoT"),
    (1239127, "Hungering Slash"),
    (1221162, "Collapsing Star"),
    (1279200, "Eradicate 1279200"),
    (1225827, "Eradicate 1225827"),
]
BOSS = "Nek'zali the Soulcoiler"


def ours(slice_name, encounter, bot):
    db = sqlite3.connect(f"{ROOT}/stacks/active/{slice_name}/logs/worldserver/bots-events.sqlite")
    start, end = db.execute("select opened_ms, ended_ms from encounter where id=?", (encounter,)).fetchone()
    guid = db.execute("select guid from bot where name=?", (bot,)).fetchone()[0]
    rows = db.execute(
        "select payload from event where type='spellhit' and guid=? and t between ? and ?", (guid, start, end)
    ).fetchall()
    hits = {}
    for (p,) in rows:
        d = json.loads(p)
        if d.get("kind") not in ("dmg", "periodic") or d.get("victim") != BOSS or d.get("caster") != bot:
            continue
        hits.setdefault(d["spell"], []).append((d["amount"] + d.get("absorbed", 0), d["crit"]))
    return hits


def reference(path):
    if path:
        doc = json.load(open(path))
    else:
        ids = ",".join(str(a) for a, _ in ABILITIES)
        out = subprocess.run(
            [f"{ROOT}/tools/wcl-ref/wcl-ref", "events", "3470", "--ability", ids, "--type", "damage", "--limit", "0", "--json"],
            capture_output=True, text=True, check=True).stdout
        doc = json.loads(out[out.index("{"):])
    hits = {}
    for ev in doc["kills"][0]["events"]:
        if ev.get("target") != BOSS or not ev["source"].startswith("DemonHunter-Devourer"):
            continue
        hits.setdefault(ev["ability"], []).append(ev["amount"] + ev.get("absorbed", 0))
    return hits


def ref_noncrit(amounts):
    if not amounts:
        return []
    base = sorted(amounts)[len(amounts) // 4]
    return [a for a in amounts if a <= 1.6 * base]


def main():
    slice_name, encounter, bot = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    o = ours(slice_name, encounter, bot)
    r = reference(sys.argv[4] if len(sys.argv) > 4 else None)
    print(f"{'ability':22} {'spell':>8} {'n':>5} {'median':>9} {'ref_n':>6} {'ref_med':>9} {'ratio':>6}   crit% ours/ref-est")
    for spell, name in ABILITIES:
        oh = o.get(spell, [])
        on = [a for a, c in oh if not c]
        rh = r.get(spell, [])
        rn = ref_noncrit(rh)
        om = statistics.median(on) if on else 0
        rm = statistics.median(rn) if rn else 0
        ratio = f"{om / rm:.2f}" if om and rm else "-"
        ocrit = 100 * sum(1 for _, c in oh if c) / len(oh) if oh else 0
        rcrit = 100 * (len(rh) - len(rn)) / len(rh) if rh else 0
        print(f"{name:22} {spell:>8} {len(oh):>5} {om:>9.0f} {len(rh):>6} {rm:>9.0f} {ratio:>6}   {ocrit:4.0f}/{rcrit:4.0f}")


if __name__ == "__main__":
    main()
