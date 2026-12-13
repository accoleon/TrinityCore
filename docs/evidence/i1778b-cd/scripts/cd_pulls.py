#!/usr/bin/env python3
"""Raid cooldown coordination measure of raid finder wing 3316 pulls (Nek'zali 3470, The Twin Fangs 3421).

usage: cd_pulls.py <bots-events.sqlite> <label> --since-ms MS [--until-ms MS] --suffixes qa,qb,... [--json out.json]

A pull is an `encounter` row of 3470 or 3421 opened in the window whose players' names all end in one of the suffixes.
Per pull, from the events written at its end: `Combat.heal.window` (the raid damage windows: driver, members hit, lowest
health a hit left, the raid healing cooldowns of the group cooldown rows active in it), `Combat.heal.cooldown_used`
(each raid healing cooldown and external cast: lane, ordered or own), `Combat.heal.tank_low` / `raid_low`, the deaths
(Vile Flood 1294605 apart), the kill time; and the `Group.controller.cooldown_plan` rows of the pull's instance in the
pull's span (plan rows, re-plan reasons, each entry's last status)."""
import argparse
import json
import sqlite3
import statistics
from collections import Counter, defaultdict

VILE_FLOOD = 1294605
BOSS = {3470: "Nek'zali", 3421: "Twin Fangs"}


def med(values):
    return round(statistics.median(values), 1) if values else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("label")
    ap.add_argument("--since-ms", type=int, required=True)
    ap.add_argument("--until-ms", type=int, default=0)
    ap.add_argument("--suffixes", required=True)
    ap.add_argument("--json")
    a = ap.parse_args()
    sfx = set(a.suffixes.split(","))
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    q = "select id, run_id, instance_id, encounter_id, opened_ms, ended_ms, result from encounter where encounter_id in (3470,3421) and opened_ms>=?"
    args = [a.since_ms]
    if a.until_ms:
        q += " and opened_ms<=?"
        args.append(a.until_ms)
    out = []
    for enc, run, inst, boss, opened, ended, result in db.execute(q + " order by id", args).fetchall():
        players = {g: (n, (qr or role or "").lower()) for g, n, role, qr in db.execute(
            "select guid, name, role, queued_role from encounter_player where encounter=?", (enc,))}
        if not players or not all(n[-2:] in sfx for n, _ in players.values()):
            continue
        p = {"encounter": enc, "boss": BOSS[boss], "instance": inst, "suffix": next(iter(players.values()))[0][-2:],
             "result": result, "duration_s": round((ended - opened) / 1000.0, 1), "windows": [], "cooldowns": []}
        tank_low, raid_low = [], []
        for typ, pl in db.execute("select type, payload from event where run_id=? and subsystem='Combat' and feature='heal' and t between ? and ? order by id",
                                  (run, ended - 1000, ended + 60000)):
            d = json.loads(pl)
            if d.get("encounter") != enc:
                continue
            if typ == "window":
                p["windows"].append({k: d.get(k) for k in ("window", "driver", "driver_name", "boss", "t_ms", "end_ms", "members_hit", "low_pct",
                                                           "damage_pct", "group_cooldowns", "cooldowns", "other_cooldowns", "externals")})
            elif typ == "cooldown_used":
                p["cooldowns"].append({k: d.get(k) for k in ("caster", "spell", "spell_name", "lane", "t_ms", "how", "window", "target")})
            elif typ == "tank_low":
                tank_low.append(d["low_pct"])
            elif typ == "raid_low" and d.get("role") != "tank":
                raid_low.append(d["low_pct"])
        # The controller's order rows of the pull's span: a group cooldown order that fired relabels a cast the report read
        # as own (a channel's cast hook comes after the fire), and names the windows a planned order served.
        fired = []
        for t, pl in db.execute("select t, payload from event where run_id=? and subsystem='Group' and feature='controller' and type='order' "
                                "and t between ? and ? and payload like '%group_cooldown%' and payload like '%\"fired\"%'", (run, opened - 2000, ended + 2000)):
            d = json.loads(pl)
            if d.get("kind") == "group_cooldown" and d.get("state") == "fired" and d.get("reason") != "own":
                fired.append((t, d["bot"], d["spell"], d.get("window_id")))
        for c in p["cooldowns"]:
            if c["how"] == "own" and c["lane"] == "group" and any(b == c["caster"] and s == c["spell"] and abs(t - (opened + c["t_ms"])) <= 1500 for t, b, s, _ in fired):
                c["how"] = "ordered"
        for w in p["windows"]:
            if w["cooldowns"]:
                parts = []
                for item in w["cooldowns"].split(";"):
                    spell, caster, how = item.split(":")
                    c = next((c for c in p["cooldowns"] if c["caster"] == caster and str(c["spell"]) == spell and c["window"] == w["window"]), None)
                    parts.append(f"{spell}:{caster}:{c['how'] if c else how}")
                w["cooldowns"] = ";".join(parts)
        fired_windows = {wid for _, _, _, wid in fired}
        p["tank_low_pct"] = min(tank_low, default=None)
        p["nontank_low_pct"] = min(raid_low, default=None)
        deaths = list(db.execute("select spell from encounter_death where encounter=?", (enc,)))
        p["deaths"] = sum(1 for s, in deaths if s != VILE_FLOOD)
        p["deaths_vile_flood"] = sum(1 for s, in deaths if s == VILE_FLOOD)
        entries = {}
        reasons = Counter()
        plan_rows = []
        for t, pl in db.execute("select t, payload from event where run_id=? and subsystem='Group' and feature='controller' and type='cooldown_plan' "
                                "and t between ? and ? order by id", (run, opened - 2000, ended + 5000)):
            d = json.loads(pl)
            if d.get("instance") != inst:
                continue
            e = entries.setdefault(d["entry"], {"plan": None, "last": None})
            if d["what"] == "plan":
                e["plan"] = d
                reasons[d["reason"]] += 1
                plan_rows.append({"t_s": round((t - opened) / 1000.0, 1), "entry": d["entry"], "driver": d["driver"], "eta_s": round(d["eta_ms"] / 1000.0, 1),
                                  "bot": d["bot"], "spell": d["spell"], "reason": d["reason"], "weight": d["weight"]})
            e["last"] = {"what": d["what"], "status": d["status"], "reason": d["reason"]}
            e["window_id"] = (1 << 62) | (inst << 32) | d["entry"]
        # A row closed as cancelled by its order's refusal whose window had a fired order (the duplicate order the
        # reactive planner gave in the same tick, the build of the after run) is fired.
        for e in entries.values():
            if e["last"] and e["last"]["status"] == "cancelled" and e["last"]["reason"].startswith("order_") and e["window_id"] in fired_windows:
                e["last"] = {"what": "outcome", "status": "fired", "reason": "fired (order row)"}
        p["plan_rows"] = plan_rows
        p["plan_reasons"] = dict(reasons)
        p["plan_outcomes"] = dict(Counter(f"{e['last']['status']}:{e['last']['reason']}" for e in entries.values() if e["last"]))
        p["plan_no_outcome"] = [eid for eid, e in entries.items() if e["last"] and e["last"]["status"] in ("planned", "issued")]
        # Each order a pull's players held in its span (every kind): its last state, by kind and driver.
        guids = set(players)
        last = {}
        for t, g, pl in db.execute("select t, guid, payload from event where run_id=? and subsystem='Group' and feature='controller' and type='order' "
                                   "and t between ? and ? order by id", (run, opened - 2000, ended + 5000)):
            if g not in guids:
                continue
            d = json.loads(pl)
            last[(d.get("kind"), d.get("order_id"))] = d
        p["order_states"] = dict(Counter(f"{d.get('kind')}|{d.get('driver') or '-'}|{d.get('state')}{'{' + d['reason'] + '}' if d.get('reason') else ''}"
                                         for d in last.values()))
        p["no_outcome_orders"] = [{k: d.get(k) for k in ("order_id", "bot", "spell", "spell_name", "driver", "driver_spell", "window_id")}
                                  for d in last.values() if d.get("kind") == "group_cooldown" and d.get("state") == "missed" and d.get("reason") == "no_outcome"]
        out.append(p)

    lines = [f"# {a.label}: {len(out)} pull(s)"]
    for boss in ("Nek'zali", "Twin Fangs"):
        ps = [p for p in out if p["boss"] == boss]
        if not ps:
            continue
        wins = [w for p in ps for w in p["windows"]]
        kills = [p for p in ps if p["result"] == "kill"]
        cds = Counter((c["lane"], c["spell_name"]) for p in kills for c in p["cooldowns"])
        lines.append(f"## {boss}")
        lines.append(f"kills {len(kills)}/{len(ps)}; kill time median {med([p['duration_s'] for p in kills])} s ({' '.join(str(p['duration_s']) for p in kills)})")
        lines.append(f"windows {len(wins)}; covered by >=1 group raid cooldown {sum(1 for w in wins if w['group_cooldowns'] >= 1)}"
                     f" ({round(100.0 * sum(1 for w in wins if w['group_cooldowns'] >= 1) / len(wins), 1) if wins else 0}%);"
                     f" with >=2 {sum(1 for w in wins if w['group_cooldowns'] >= 2)}; lowest health median over windows {med([w['low_pct'] for w in wins])}")
        nvf = [w for w in wins if w["driver"] != VILE_FLOOD]
        lines.append(f"windows without Vile Flood {len(nvf)}; covered >=1 {sum(1 for w in nvf if w['group_cooldowns'] >= 1)}; lowest health median {med([w['low_pct'] for w in nvf])}")
        lines.append(f"deaths (not Vile Flood) {sum(p['deaths'] for p in ps)}; Vile Flood deaths {sum(p['deaths_vile_flood'] for p in ps)}")
        lines.append(f"lowest tank health per pull {[p['tank_low_pct'] for p in ps]} median {med([p['tank_low_pct'] for p in ps if p['tank_low_pct'] is not None])};"
                     f" lowest non-tank {[p['nontank_low_pct'] for p in ps]} median {med([p['nontank_low_pct'] for p in ps if p['nontank_low_pct'] is not None])}")
        lines.append(f"cooldowns per kill (lane, spell: total over {len(kills)} kills): " + "; ".join(f"{l} {n}: {c}" for (l, n), c in sorted(cds.items())))
        lines.append(f"plan rows {sum(len(p['plan_rows']) for p in ps)}; reasons {dict(sum((Counter(p['plan_reasons']) for p in ps), Counter()))};"
                     f" outcomes {dict(sum((Counter(p['plan_outcomes']) for p in ps), Counter()))}; entries with no outcome {sum(len(p['plan_no_outcome']) for p in ps)}")
        own = Counter(c["spell_name"] for p in kills for c in p["cooldowns"] if c["lane"] == "group" and c["how"] == "own")
        lines.append(f"own (unordered) group raid cooldown casts {sum(own.values())} {dict(own)}; ordered {sum(1 for p in kills for c in p['cooldowns'] if c['lane'] == 'group' and c['how'] == 'ordered')}")
        states = sum((Counter(p["order_states"]) for p in ps), Counter())
        lines.append("order states (kind|driver|state{reason}: count): " + "; ".join(f"{k}: {v}" for k, v in sorted(states.items())))
        lines.append(f"group cooldown missed{{no_outcome}} orders {sum(len(p['no_outcome_orders']) for p in ps)}: "
                     + "; ".join(f"{o['bot']} {o['spell_name']} ({o['driver']} {o['driver_spell']})" for p in ps for o in p["no_outcome_orders"]))
        for p in ps:
            lines.append(f"- pull {p['encounter']} {p['suffix']} i{p['instance']} {p['result']} {p['duration_s']} s; tank low {p['tank_low_pct']}, non-tank low {p['nontank_low_pct']},"
                         f" deaths {p['deaths']} (+{p['deaths_vile_flood']} Vile Flood)")
            for w in p["windows"]:
                lines.append(f"    window {w['window']} t={w['t_ms'] / 1000.0:.0f}-{w['end_ms'] / 1000.0:.0f}s {w['driver_name']} ({w['driver']}) by {w['boss']}: hit {w['members_hit']},"
                             f" low {w['low_pct']}%, damage {w['damage_pct']}%; group cd [{w['cooldowns']}] other [{w['other_cooldowns']}] ext [{w['externals']}]")
            for c in p["cooldowns"]:
                lines.append(f"    cd t={c['t_ms'] / 1000.0:.1f}s {c['caster']} {c['spell_name']} ({c['lane']}, {c['how']}) window {c['window']} {c['target'] or ''}")
            for r in p["plan_rows"]:
                lines.append(f"    plan t={r['t_s']}s entry {r['entry']} driver {r['driver']} eta {r['eta_s']}s -> {r['bot']} {r['spell']} ({r['reason']}, weight {r['weight']})")
            if p["plan_outcomes"]:
                lines.append(f"    plan outcomes {p['plan_outcomes']}; no outcome {p['plan_no_outcome']}")
    print("\n".join(lines))
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


main()
