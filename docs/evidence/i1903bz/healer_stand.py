#!/usr/bin/env python3
"""The Restoration Shaman at the first stand of each party: healing done (effective, overheal), casts by spell, the
rotation's idle/not_cast reasons, mana from the cast rows' power_before (first and last reading in the window), and the
party's lowest health percent while the window lasts.

Usage: healer_stand.py DB RUN WINDOW_S SUFFIX [SUFFIX ...]
Reference (Rq8vjW6TXLaMwYPA#1, 28-60 s): about 280k healing per second, mana 100 -> 82 %, Chain Heal 8, Healing Wave 7,
Riptide 5 casts in 32 s.
"""
import collections, json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run, win = int(sys.argv[2]), float(sys.argv[3])
names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
inv = {n: g for g, n in names.items()}
J = lambda p: json.loads(p) if p and p.startswith("{") else {}
SPELL = {77472: "Healing Wave", 1064: "Chain Heal", 61295: "Riptide", 73685: "Unleash Life", 5394: "Healing Stream",
         1267068: "Healing Stream", 378081: "Nature's Swiftness", 108271: "Astral Shift", 462854: "Skyfury",
         188443: "Chain Lightning", 188196: "Lightning Bolt", 470411: "Flame Shock", 51505: "Lava Burst", 73920: "Healing Rain",
         444995: "Surging Totem", 108280: "Healing Tide", 52127: "Water Shield", 974: "Earth Shield"}
print(f"party | heal/s effective | overheal % | mana start -> end (max 283920) | party min hp % | casts | gates")
for suf in sys.argv[4:]:
    tank, healer = inv.get(("Viadok" + suf)[:12]), inv.get(("Kukokarn" + suf)[:12])
    if not tank or not healer:
        continue
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    if not st:
        print(f"{suf} | no stand"); continue
    t0 = st[0]; t1 = t0 + int(win * 1000)
    eff = over = 0; casts = collections.Counter(); gates = collections.Counter(); mana = []
    for t, f, ty, p in db.execute("SELECT t, feature, type, payload FROM event WHERE run_id=? AND guid=? AND t BETWEEN ? AND ? ORDER BY t", (run, healer, t0, t1)):
        d = J(p)
        if f == "heal" and ty == "done":
            eff += d.get("effective") or 0; over += d.get("overheal") or 0
        elif f == "rotation" and ty in ("cast_verified", "cast_unverified"):
            casts[SPELL.get(d.get("spell"), d.get("spell"))] += 1
            if d.get("power_before") is not None:
                mana.append(d["power_before"])
        elif f == "rotation" and ty == "cast" and d.get("what") in ("not_cast", "idle"):
            gates[d.get("gate") or d.get("why")] += 1
    q = ",".join(str(inv[n]) for n in inv if n.endswith(suf) and n[:-len(suf)] in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"))
    low = db.execute(f"SELECT min(100.0*json_extract(payload,'$.target_hp')/json_extract(payload,'$.target_max_hp')) FROM event WHERE run_id=? AND guid IN ({q}) AND feature='heal' AND type='done' AND t BETWEEN ? AND ? AND json_extract(payload,'$.target_entry')=0", (run, t0, t1)).fetchone()[0]
    print(f"{suf} | {eff / win / 1000:.0f}k | {100 * over / max(1, eff + over):.0f} | " + (f"{mana[0]} -> {mana[-1]}" if mana else "-")
          + f" | {low or 0:.0f} | " + ", ".join(f"{k} {v}" for k, v in casts.most_common(9)) + " | " + ", ".join(f"{k} {v}" for k, v in gates.most_common(4)))
