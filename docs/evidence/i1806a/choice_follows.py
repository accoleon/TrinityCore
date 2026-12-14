"""Every Group.controller.strategy row: verdict == boss iff damage_ok and heal_ok (damage_ok: horizon_eta within 300 s and
margin_s = rage_eta - horizon_eta * (1 + kill_margin) >= 0; heal_ok: heal_ps >= taken_ps * margin), and the choice is the
verdict unless a GM forced it (forced_*) or the hysteresis held the previous one (settling / hold_margin).
python3 choice_follows.py <bots-events.sqlite> <since epoch ms>"""
import json, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
n = bad = 0
for t, p in db.execute("select t, payload from event where subsystem='Group' and feature='controller' and type='strategy' and t >= ?",
                       (int(sys.argv[2]),)):
    p = json.loads(p)
    n += 1
    margin_s = p["rage_eta"] - p["horizon_eta"] * (1 + p["kill_margin"])
    damage_ok = p["horizon_eta"] > 0 and p["horizon_eta"] <= 300 and margin_s >= -1e-3
    heal_ok = p["taken_ps"] <= 0 or p["heal_ps"] >= p["taken_ps"] * p["margin"] - 1e-3
    verdict = "boss" if damage_ok and heal_ok else "split"
    held = p["why"] in ("settling", "hold_margin")
    forced = p["why"].startswith("forced_")
    ok = verdict == p["verdict"] and damage_ok == p["damage_ok"] and heal_ok == p["heal_ok"] and (forced or held or p["choice"] == verdict)
    if not ok:
        bad += 1
    print(f"{'ok ' if ok else 'BAD'} fight_s {p['fight_s']:6.1f} horizon {p['horizon_eta']:6.1f} rage {p['rage_eta']:6.1f} margin_s {margin_s:7.1f} "
          f"heal {p['heal_ps']:9.0f} taken {p['taken_ps']:9.0f} x{p['margin']:.2f} -> verdict {p['verdict']:5} choice {p['choice']:5} ({p['why']})")
print(f"{n} rows, {n - bad} follow their inputs, {bad} do not")
