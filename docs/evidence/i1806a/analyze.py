"""Per pull: the strategy event's inputs and choice, the projection against the measure.

python3 analyze.py <bots-events.sqlite> <encounter id>...

measured_boss_dps = the players' damage on Nek'zali over the pull (what bot_dps_model fits: single-target damage);
measured_all_dps = every player damage row over the pull; taken = every player's damage taken (amount + absorbed)
over the pull. projected_dps = the sum of the pull's Group.controller.bot_projection rows (dps x presence); a pull
without them (the bots tip) takes the same-named bot's projection of another pull (the stage file's roster is the
same in every copy, only the name suffix differs).
"""
import json
import re
import sqlite3
import statistics
import sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
db.row_factory = sqlite3.Row
ids = [int(a) for a in sys.argv[2:]]


ROSTER = ("Doukrath,Thaedrelx,Flolarsiar,Getelsith,Hahorx,Vlishougels,Breltok,Bezeik,Reglae,Briafaes,Sithelrir,Gedorzeix,"
          "Kiatox,Brebroularx,Shasuhiath,Tharmax,Thaenor,Zeflarm,Batregler,Saeleitou,Bogil,Keiheivlorl,Serakrur,Butei,"
          "Mellezel").split(",")


def base(name):
    """The stage file's roster name a suffixed copy was made from (base + one letter)."""
    hits = [r for r in ROSTER if name and name.startswith(r) and len(name) - len(r) <= 1]
    return max(hits, key=len) if hits else name


# projections by base name from every pull that has them
proj_by_base = {}
for r in db.execute("select e.payload, b.name from event e join bot b on b.guid = e.guid "
                    "where e.subsystem='Group' and e.feature='controller' and e.type='bot_projection'"):
    p = json.loads(r["payload"])
    proj_by_base[base(r["name"])] = p

rows = []
for eid in ids:
    enc = db.execute("select * from encounter where id=?", (eid,)).fetchone()
    dur = (enc["ended_ms"] - enc["opened_ms"]) / 1000.0
    players = db.execute("select guid, name, deaths from encounter_player where encounter=?", (eid,)).fetchall()
    guids = {p["guid"] for p in players}
    deaths = sum(p["deaths"] for p in players)
    boss = db.execute("select damage_players from encounter_target where encounter=? and name=? "
                      "order by damage_players desc limit 1", (eid, enc["name"])).fetchone()
    boss_dmg = boss["damage_players"] if boss else 0
    all_dmg = db.execute("select coalesce(sum(damage_players),0) from encounter_target where encounter=?", (eid,)).fetchone()[0]
    taken = db.execute("select coalesce(sum(amount),0), coalesce(sum(absorbed),0) from encounter_spell "
                       "where encounter=? and kind='taken'", (eid,)).fetchone()
    healed = db.execute("select coalesce(sum(amount),0), coalesce(sum(overheal),0) from encounter_spell "
                        "where encounter=? and kind in ('heal','absorb')", (eid,)).fetchone()
    # the pull's own projection rows, else the roster's
    own = []
    for r in db.execute("select guid, payload from event where subsystem='Group' and feature='controller' and type='bot_projection' "
                        "and t between ? and ?", (enc["opened_ms"] - 5000, enc["ended_ms"])):
        if r["guid"] in guids:
            own.append(json.loads(r["payload"]))
    if own:
        projected = sum(p["dps"] * p.get("presence", 1.0) for p in own)
        heal_proj = sum(p.get("hps_gross", 0.0) for p in own)
        src = "pull"
    else:
        projected = sum(proj_by_base.get(base(p["name"]), {}).get("dps", 0.0) for p in players)
        heal_proj = sum(proj_by_base.get(base(p["name"]), {}).get("hps_gross", 0.0) for p in players)
        src = "roster"
    strat = []
    for r in db.execute("select t, guid, type, payload from event where subsystem='Group' and feature='controller' "
                        "and type in ('strategy','target_strategy') and t between ? and ? order by t",
                        (enc["opened_ms"] - 5000, enc["ended_ms"])):
        if r["guid"] in guids:
            strat.append((r["type"], json.loads(r["payload"])))
    first = next((p for t, p in strat if t == "strategy"), None)
    first_old = next((p for t, p in strat if t == "target_strategy"), None)
    rows.append(dict(id=eid, result=enc["result"], dur=dur, deaths=deaths, boss_dps=boss_dmg / dur, all_dps=all_dmg / dur,
                     taken_ps=(taken[0] + taken[1]) / dur, taken_amount_ps=taken[0] / dur, healed_ps=healed[0] / dur,
                     projected=projected, heal_proj=heal_proj, src=src, first=first, first_old=first_old,
                     changes=[(round(p.get("fight_s", 0), 1), p.get("choice") or p.get("strategy"), p.get("why")) for t, p in strat
                              if t == ("strategy" if first else "target_strategy")]))

print(f"{'pull':>4} {'result':6} {'kill_s':>6} {'deaths':>6} {'boss_dps':>9} {'proj_dps':>9} {'err%':>6} {'all_dps':>9} "
      f"{'taken_ps':>9} {'healed_ps':>9} {'proj_src':8}")
for r in rows:
    err = 100.0 * (r["projected"] - r["boss_dps"]) / r["boss_dps"] if r["boss_dps"] else 0.0
    r["err"] = err
    print(f"{r['id']:>4} {r['result']:6} {r['dur']:6.1f} {r['deaths']:6} {r['boss_dps']:9.0f} {r['projected']:9.0f} {err:6.1f} "
          f"{r['all_dps']:9.0f} {r['taken_ps']:9.0f} {r['healed_ps']:9.0f} {r['src']:8}")
print()
for r in rows:
    f = r["first"]
    if f:
        print(f"pull {r['id']}: first strategy row at {f['fight_s']:.1f} s: raid_dps {f['raid_dps']:.0f} (prior {f['prior_dps']:.0f}, "
              f"measured {f['measured_dps']:.0f} x{f['measured_weight']:.2f}), kill_eta {f['kill_eta']:.1f} s (actual {r['dur']:.1f} s, "
              f"{100.0 * (f['kill_eta'] - r['dur']) / r['dur']:+.1f}%), horizon_eta {f['horizon_eta']:.1f}, rage_eta {f['rage_eta']:.1f}, "
              f"margin_s {f['margin_s']:.1f}, damage_ok {f['damage_ok']}; heal_ps {f['heal_ps']:.0f} (model {f['heal_model_ps']:.0f}, "
              f"mana share min {f['mana_share_min']:.2f}), taken_ps {f['taken_ps']:.0f} (actual {r['taken_ps']:.0f}, "
              f"{100.0 * (f['taken_ps'] - r['taken_ps']) / r['taken_ps']:+.1f}%; base {f['base_taken_ps']:.0f}, stacks {f['stacks']:.2f}, "
              f"max {f['max_stacks']}, rites {f['rites']}), margin {f['margin']}, heal_ok {f['heal_ok']} -> {f['choice']} ({f['why']})")
    elif r["first_old"]:
        f = r["first_old"]
        print(f"pull {r['id']}: first target_strategy row (bots tip) at {f['fight_s']:.1f} s: prior {f['prior_rate']:.0f}, "
              f"kill_total_s {f['kill_total_s']:.1f} (actual {r['dur']:.1f}), rage_s {f['rage_s']:.1f}, margin_s {f['margin_s']:.1f} -> "
              f"{f['strategy']} ({f['why']})")
    print(f"   changes: {r['changes']}")
print()
kills = [r["dur"] for r in rows if r["result"] == "kill"]
if kills:
    print(f"kill median {statistics.median(kills):.1f} s, worst {max(kills):.1f} s, n {len(kills)}")
within = sum(1 for r in rows if abs(r["err"]) <= 15.0)
print(f"raid projection within 15% of the measured boss damage a second: {within}/{len(rows)}")
