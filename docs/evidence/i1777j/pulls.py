#!/usr/bin/env python3
"""Per pull of raid finder Nek'zali 3470: start (PST), kill time, deaths, rites (Restless Amani at the well), stage times,
Intermission length, each Echo of Jawae's death from the phase start (the Intermission stage note), whether the
Intermission's Restless Amani wave (1295397) was cast, Venomfang Juggernaut damage, the party's Group.controller.strategy
and Group.controller.kill_order rows, and the target orders left unacknowledged.
The Echo deaths come from `telemetry <slice> encounter N --ref --json` (its `units`), read from <dir>/encounter-N-ref.json.
Usage: pulls.py <bots-events.sqlite> <set>=<Server.log>:<dir>:<id,id,...> ...   (a set's pulls are encounter ids of that boot;
a set named twice pools its boots; `before` against `after`: Mann-Whitney U, two-sided normal approximation)"""
import json, re, sqlite3, statistics, sys
from collections import Counter
from datetime import datetime, timezone, timedelta

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
PST = timezone(timedelta(hours=-8))
LINE = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] (.*)")


def server_lines(path):
    by_instance = {}
    with open(path, errors="replace") as f:
        for line in f:
            m = LINE.search(line)
            if m:
                by_instance.setdefault(int(m.group(2)), []).append((float(m.group(1)), m.group(3)))
    return by_instance


def rows(kind, opened, ended, names, encounter=True):
    q = ("select ev.t, ev.payload from event ev join bot b on b.guid=ev.guid where ev.subsystem='Group' and ev.feature='controller' "
         "and ev.type=? and ev.t between ? and ? and b.name in (%s) order by ev.t" % ",".join("?" * len(names)))
    for t, payload in db.execute(q, (kind, opened - 3000, ended + 2000, *names)):
        p = json.loads(payload)
        if not encounter or p.get("encounter") == 3470:
            yield t, p


summary, deaths_by, waves_by = {}, {}, {}
for arg in sys.argv[2:]:
    name, rest = arg.split("=")
    log, tdir, ids = rest.split(":")
    lines = server_lines(log)
    kills, deaths_all, waves = [], [], 0
    print(f"== {name} ({log.split('/')[-1]})")
    for e in [int(x) for x in ids.split(",")]:
        opened, ended, result, instance = db.execute("select opened_ms, ended_ms, result, instance_id from encounter where id=?", (e,)).fetchone()
        kill = (ended - opened) / 1000.0
        kills.append(kill)
        deaths = db.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (e,)).fetchone()[0]
        deaths_all.append(deaths)
        who = [f"{r[0]}@{(r[1]-opened)/1000:.0f}s {r[2]}" for r in db.execute(
            "select p.name, d.t_ms, d.spell from encounter_death d join encounter_player p on p.encounter=d.encounter and p.guid=d.guid "
            "where d.encounter=?", (e,))]
        notes = db.execute("select t_ms, key, value, text from encounter_note where encounter=? order by t_ms", (e,)).fetchall()
        rites = sum(1 for n in notes if n[1] == "amani_at_well")
        stages = [(n[0] / 1000, n[3]) for n in notes if n[1] == "stage"]
        inter = next((t for t, s in stages if "-> Intermission" in s), None)
        two = next((t for t, s in stages if "-> Stage Two" in s), None)
        jug = db.execute("select coalesce(sum(damage_players),0) from encounter_target where encounter=? and entry=261477", (e,)).fetchone()[0]
        names = [r[0] for r in db.execute("select name from encounter_player where encounter=?", (e,))]
        start = datetime.fromtimestamp(opened / 1000, PST).strftime("%H:%M:%S")
        ilines = lines.get(instance, [])
        try:
            units = json.load(open(f"{tdir}/encounter-{e}-ref.json")).get("units", [])
        except FileNotFoundError:
            units = []
        echo_deaths = sorted(u["death_s"] - inter for g in units if g["entry"] == 263050 for u in g["units"]
                             if u.get("death_s") is not None and inter is not None)
        wave = any("1295397 Restless Amani" in s and "Intermission" in s for t, s in ilines)
        nowave = any("no Intermission Restless Amani" in s for t, s in ilines)
        waves += wave
        il = f"{two - inter:.1f}" if inter is not None and two is not None else "-"
        print(f"pull {e} (instance {instance}): start {start} PST, {result} {kill:.1f} s, deaths {deaths} {who}, rites {rites}, "
              f"stages {[f'{t:.1f}' for t, _ in stages]}, Intermission {il} s, Echo deaths from the phase start "
              f"{[f'{t:.1f}' for t in echo_deaths]}, phase wave {'CAST' if wave else ('not cast' if nowave else '?')}, Juggernaut {jug/1e6:.1f} M")
        for t, p in rows("strategy", opened, ended, names):
            print(f"   strategy   {(t-opened)/1000:6.1f}s {p.get('phase')} {p.get('choice')} {p.get('why')} rate {p.get('raid_dps',0)/1e6:.2f} M "
                  f"(prior {p.get('prior_dps',0)/1e6:.2f}, measured {p.get('measured_dps',0)/1e6:.2f} x{p.get('measured_weight',0):.2f}) "
                  f"kill_eta {p.get('kill_eta',0):.1f} rage_eta {p.get('rage_eta',0):.1f} margin {p.get('margin_s',0):.1f} rites {p.get('rites')}")
        for t, p in rows("kill_order", opened, ended, names):
            opts = " ".join(f"{o} first {p.get(o+'_first_s',0):.1f} last {p.get(o+'_last_s',0):.1f} beats {p.get(o+'_before_wave')}"
                            for o in ("together", "nearest_first", "lowest_first", "first_by_deadline"))
            print(f"   kill_order {(t-opened)/1000:6.1f}s {p.get('order')} ({p.get('why')}) phase {p.get('phase_s',0):.1f} s, wave left "
                  f"{p.get('wave_left_s',0):.1f} s, rate {p.get('rate',0)/1e6:.2f} M | {opts}")
        states = {}
        for t, p in rows("order", opened, ended, names, encounter=False):
            if p.get("kind") == "target":
                states.setdefault((p["bot"], p["order_id"]), []).append(p["state"])
        unacked = sum(1 for s in states.values() if set(s) <= {"issued"})
        print(f"   target orders {len(states)}, unacknowledged {unacked}, last states {dict(Counter(s[-1] for s in states.values()))}")
    print(f"   kill median {statistics.median(kills):.1f} s, mean {statistics.mean(kills):.1f}, worst {max(kills):.1f}, n {len(kills)}, "
          f"deaths {sum(deaths_all)}, phase wave cast in {waves}")
    summary.setdefault(name, []).extend(kills)
    deaths_by.setdefault(name, []).extend(deaths_all)
    waves_by[name] = waves_by.get(name, 0) + waves
for name, kills in summary.items():
    print(f"== pooled {name}: kill median {statistics.median(kills):.1f} s, mean {statistics.mean(kills):.1f}, best {min(kills):.1f}, "
          f"worst {max(kills):.1f}, n {len(kills)}, deaths {sum(deaths_by[name])}, phase wave cast in {waves_by[name]}")
if "before" in summary and "after" in summary:
    a, ka, b, kb = "before", summary["before"], "after", summary["after"]
    u = sum(1.0 if x > y else 0.5 if x == y else 0.0 for x in ka for y in kb)
    n1, n2 = len(ka), len(kb)
    mu, sd = n1 * n2 / 2, (n1 * n2 * (n1 + n2 + 1) / 12) ** 0.5
    z = (abs(u - mu) - 0.5) / sd
    import math
    p = math.erfc(z / math.sqrt(2))
    print(f"Mann-Whitney {a} vs {b}: U {u:.1f}, z {z:.2f}, two-sided p {p:.3f}; median {statistics.median(ka):.1f} vs {statistics.median(kb):.1f}")
