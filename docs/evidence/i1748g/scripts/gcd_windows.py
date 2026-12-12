#!/usr/bin/env python3
"""Group cooldown windows of Nek'zali pulls, from a side's raw Server.log and bots-events.sqlite.

Usage: gcd_windows.py <Server.log> <bots-events.sqlite> --encounters 1,2,3 [--json out.json]

Per counted pull (encounter row -> its instance id -> its party = the encounter_player rows):
  * raid_cooldown windows: each boss cast of a bot_encounter_raid_cooldown spell + 28..40 s, clipped to the kill. The cast
    times are the Combat.encounter.raid_cooldown_cast rows (the stamp BotEncounter::RaidCooldownWindow reads, at the
    cast's completion, triggered casts included; casts up to 40 s before the pull opened count) when the DB has them
    (`--windows rows`), else the Server.log `[3470 t=..s iN] ... casts` lines (`--windows log`: cast start, logged
    casts only);
  * group-deadly windows: >= 3 distinct members with a Combat.timeline.deadly row inside 1.5 s, extended while that
    holds, end = last row + 1.5 s;
  * hp windows: the instants >= 5 members stand at or below 70 % health (each member's health is its latest
    damage-taken `hp/max_hp` or heal-done `target_hp_pct` sample), merged with a 1.5 s gap.
Group cooldown casts = Combat.rotation.cast_verified and cast_unverified rows (Power Word: Barrier, a ground spell, has only the latter) of the group cooldown spells by a party member inside the pull.
A cast's gate (the trace): `deadly` when its Combat.timeline.group_cooldown row says members_deadly >= threshold, else
`window` when it falls in a raid_cooldown window, else `hp70` when >= 5 members stood <= 70 % at the cast, else `?`;
`claim_expired` = the party's previous group cooldown is more than Bot.Timeline.HorizonMs (6 s) before it.
A member has a group cooldown ready in a window when it cast that spell in some counted pull of the side (it knows it)
and has not cast it earlier in this pull (every one of these cooldowns is >= 120 s; the pulls last <= 200 s and
start with every cooldown ready, so one cast per pull is the cooldown state; 2-minute ones are checked by time).
"""
import argparse
import json
import re
import sqlite3
from collections import defaultdict

RAID_CASTS = {1285681: "Soulcoil Ignition", 1295124: "Ritual of Awakening", 1299673: "Invoke"}
FROM_MS, TO_MS = 28000, 40000
# Spells the window/hp rows cast (raid cooldowns) and the deadly-only rows' spells.
WINDOW_SPELLS = {740: 180000, 31821: 180000, 62618: 180000, 64843: 180000, 98008: 180000, 108280: 180000,
                 115310: 180000, 363534: 240000, 359816: 120000}
DEADLY_SPELLS = {374227: 120000, 97462: 180000, 51052: 240000, 196718: 300000, 388615: 1000}
ALL_SPELLS = {**WINDOW_SPELLS, **DEADLY_SPELLS}
NAMES = {740: "Tranquility", 31821: "Aura Mastery", 62618: "Power Word: Barrier", 64843: "Divine Hymn",
         98008: "Spirit Link Totem", 108280: "Healing Tide Totem", 115310: "Revival", 363534: "Rewind",
         359816: "Dream Flight", 374227: "Zephyr", 97462: "Rallying Cry", 51052: "Anti-Magic Zone", 196718: "Darkness",
         388615: "Restoral"}
HORIZON_MS = 6000
DEADLY_MEMBERS = 3


def boss_casts(log_path):
    out = defaultdict(list)  # instance id -> [(t_ms, spell)]
    rx = re.compile(r"\[3470 t=([0-9.]+)s i([0-9]+)\] .* casts ([0-9]+) ")
    with open(log_path, errors="replace") as f:
        for line in f:
            if "[3470 t=" not in line or " casts " not in line:
                continue
            m = rx.search(line)
            if m and int(m.group(3)) in RAID_CASTS:
                out[int(m.group(2))].append((int(float(m.group(1)) * 1000), int(m.group(3))))
    return out


def merge(intervals, gap=0):
    intervals = sorted(intervals)
    out = []
    for s, e, *rest in intervals:
        if out and s <= out[-1][1] + gap:
            out[-1][1] = max(out[-1][1], e)
        else:
            out.append([s, e, *rest])
    return out


def row_casts(db, inst, opened, ended):
    out = []
    for t, p in db.execute("select t, payload from event where subsystem='Combat' and feature='encounter' and type='raid_cooldown_cast' "
                           "and t between ? and ?", (opened - TO_MS, ended)):
        d = json.loads(p)
        if d.get("instance_id") == inst and d.get("caster_entry") == 259927 and d.get("spell") in RAID_CASTS:
            out.append((t - opened, d["spell"]))
    return sorted(out)


def analyse(log_path, db_path, encounters, source="auto"):
    db = sqlite3.connect(f"file:{db_path}?mode=ro", uri=True)
    casts_by_inst = boss_casts(log_path)
    has_rows = db.execute("select count(*) from event where subsystem='Combat' and feature='encounter' "
                          "and type='raid_cooldown_cast'").fetchone()[0] > 0
    use_rows = source == "rows" or (source == "auto" and has_rows)
    pulls = []
    knows = defaultdict(set)  # name base (no suffix) -> spells
    raw = {}
    for enc in encounters:
        row = db.execute("select instance_id, opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
        inst, opened, ended, result = row
        members = {g: (n, role, spec) for g, n, role, spec in
                   db.execute("select guid, name, role, spec from encounter_player where encounter=? and is_bot=1", (enc,))}
        names = {n: g for g, (n, _, _) in members.items()}
        deaths = db.execute("select count(*) from encounter_death where encounter=?", (enc,)).fetchone()[0]
        q = ",".join(str(g) for g in members)
        gcd = []
        for t, g, p in db.execute(f"select t, guid, payload from event where subsystem='Combat' and feature='rotation' "
                                  f"and type in ('cast_verified','cast_unverified') and guid in ({q}) and t between ? and ? order by t",
                                  (opened, ended)):
            spell = json.loads(p)["spell"]
            if spell in ALL_SPELLS:
                gcd.append({"t": t - opened, "guid": g, "bot": members[g][0], "spell": spell})
        claims = [(t - opened, g, json.loads(p)) for t, g, p in db.execute(
            f"select t, guid, payload from event where subsystem='Combat' and feature='timeline' and type='group_cooldown' "
            f"and guid in ({q}) and t between ? and ? order by t", (opened, ended))]
        deadly = []
        for t, p in db.execute("select t, payload from event where subsystem='Combat' and feature='timeline' and type='deadly' "
                               "and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            if d.get("member") in names:
                deadly.append((t - opened, d["member"]))
        hp_samples = []
        for t, g, p in db.execute(f"select t, guid, payload from event where subsystem='Combat' and feature='damage' and type='taken' "
                                  f"and guid in ({q}) and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            if d.get("max_hp"):
                hp_samples.append((t - opened, g, 100.0 * d["hp"] / d["max_hp"]))
        for t, p in db.execute("select t, payload from event where subsystem='Combat' and feature='heal' and type='done' "
                               "and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            if d.get("target") in names and d.get("target_hp_pct") is not None:
                hp_samples.append((t - opened, names[d["target"]], float(d["target_hp_pct"])))
        hp_samples.sort()
        orders = [(t - opened, json.loads(p)) for t, p in db.execute(
            "select t, payload from event where subsystem='Group' and feature='controller' and type='order' and t between ? and ? "
            "and payload like '%\"kind\":\"group_cooldown\"%'", (opened - 1000, ended + 5000))]
        orders = [(t, o) for t, o in orders if o.get("bot") in names]
        raw[enc] = dict(inst=inst, dur=ended - opened, result=result, deaths=deaths, members=members, gcd=gcd,
                        claims=claims, deadly=deadly, hp=hp_samples, orders=orders,
                        boss=row_casts(db, inst, opened, ended) if use_rows else sorted(casts_by_inst.get(inst, [])))
        for c in gcd:
            knows[c["bot"][:-2]].add(c["spell"])
    for enc in encounters:
        r = raw[enc]
        dur = r["dur"]
        # windows
        windows = []
        for t, spell in r["boss"]:
            if t + FROM_MS < dur and t + TO_MS > 0:
                windows.append({"kind": "raid_cooldown", "driver": RAID_CASTS[spell], "start": max(0, t + FROM_MS),
                                "end": min(t + TO_MS, dur)})
        # group-deadly windows
        dl = sorted(r["deadly"])
        gd = []
        for i, (t, _) in enumerate(dl):
            members = {m for tt, m in dl if t - 1500 <= tt <= t}
            if len(members) >= DEADLY_MEMBERS:
                gd.append((t - 1500 if False else t, t + 1500))
        for s, e in merge([list(x) for x in gd]):
            windows.append({"kind": "group_deadly", "driver": "group_deadly", "start": s, "end": min(e, dur)})
        # hp70 windows
        cur = {}
        low_instants = []
        for t, g, pct in r["hp"]:
            cur[g] = pct
            if sum(1 for v in cur.values() if v <= 70.0) >= 5:
                low_instants.append(t)
        hpw = merge([[t, t + 500] for t in low_instants], gap=1500)
        for s, e in hpw:
            windows.append({"kind": "hp70", "driver": "hp70", "start": s, "end": min(e, dur)})
        windows.sort(key=lambda w: w["start"])
        # per-window casts, lowest health, ready-but-unused
        def hp_at(t):
            c = {}
            for tt, g, pct in r["hp"]:
                if tt > t:
                    break
                c[g] = pct
            return c
        for w in windows:
            w["casts"] = [(c["t"], c["bot"], NAMES[c["spell"]]) for c in r["gcd"] if w["start"] <= c["t"] <= w["end"]]
            lows = [pct for t, g, pct in r["hp"] if w["start"] <= t <= w["end"]]
            w["lowest_pct"] = round(min(lows), 1) if lows else None
            ready = []
            for g, (n, role, spec) in r["members"].items():
                for spell in sorted(knows.get(n[:-2], ())):
                    if w["kind"] == "raid_cooldown" or w["kind"] == "hp70":
                        if spell not in WINDOW_SPELLS:
                            continue
                    prior = [c["t"] for c in r["gcd"] if c["bot"] == n and c["spell"] == spell and c["t"] < w["start"]]
                    if not prior or w["start"] - prior[-1] >= ALL_SPELLS[spell]:
                        ready.append(f"{n}:{NAMES[spell]}")
            w["ready"] = ready
        # outside any window
        def in_any(t, kinds):
            return any(w["start"] <= t <= w["end"] for w in windows if w["kind"] in kinds)
        outside = [(c["t"], c["bot"], NAMES[c["spell"]]) for c in r["gcd"]
                   if not in_any(c["t"], ("raid_cooldown", "group_deadly", "hp70"))]
        # trace per cast
        trace = []
        prev_t = None
        for c in r["gcd"]:
            claim = next((p for t, g, p in r["claims"] if g == c["guid"] and p["spell"] == c["spell"] and abs(t - c["t"]) <= 1500), None)
            md = claim["members_deadly"] if claim else None
            hpc = hp_at(c["t"])
            low70 = sum(1 for v in hpc.values() if v <= 70.0)
            if md is not None and md >= DEADLY_MEMBERS:
                gate = "deadly"
            elif in_any(c["t"], ("raid_cooldown",)):
                gate = "window"
            elif low70 >= 5:
                gate = "hp70"
            else:
                gate = "?"
            trace.append({"t": round(c["t"] / 1000, 1), "bot": c["bot"], "spell": NAMES[c["spell"]], "gate": gate,
                          "members_deadly": md, "members_le70": low70, "claim_row": claim is not None,
                          "since_prev_s": None if prev_t is None else round((c["t"] - prev_t) / 1000, 1),
                          "claim_expired": prev_t is None or c["t"] - prev_t > HORIZON_MS})
            prev_t = c["t"]
        # orders
        ocount = defaultdict(int)
        for t, o in r["orders"]:
            key = o["state"] + (f"{{{o['reason']}}}" if o.get("reason") else "")
            ocount[key] += 1
        pulls.append({"encounter": enc, "instance": r["inst"], "duration_s": round(dur / 1000, 1), "result": r["result"],
                      "deaths": r["deaths"], "windows": windows, "outside": outside, "trace": trace,
                      "orders": dict(ocount), "boss_casts": r["boss"],
                      "lowest_pull_pct": round(min(p for _, _, p in r["hp"]), 1) if r["hp"] else None,
                      "window_source": "rows" if use_rows else "log"})
    return pulls


def report(pulls):
    lines = []
    tot = defaultdict(int)
    for p in pulls:
        lines.append(f"## encounter {p['encounter']} instance i{p['instance']} {p['result']} {p['duration_s']} s deaths {p['deaths']}")
        lines.append(f"boss raid casts (s, {p['window_source']}): {', '.join(f'{t/1000:.1f} {RAID_CASTS[s]}' for t, s in p['boss_casts'])}")
        lines.append("| window | driver | start-end s | group cooldowns | n | lowest member hp % | ready unused |")
        lines.append("|---|---|---|---|---|---|---|")
        for w in p["windows"]:
            n = len(w["casts"])
            casts = "; ".join(f"{t/1000:.1f} {b} {s}" for t, b, s in w["casts"]) or "-"
            ready = ", ".join(w["ready"]) if n == 0 else ""
            lines.append(f"| {w['kind']} | {w['driver']} | {w['start']/1000:.1f}-{w['end']/1000:.1f} | {casts} | {n} | "
                         f"{w['lowest_pct']} | {ready or '-'} |")
            k = w["kind"]
            tot[f"{k}.windows"] += 1
            tot[f"{k}.n{min(n, 2)}"] += 1
            if n == 0 and w["ready"]:
                tot[f"{k}.none_while_ready"] += 1
        lines.append(f"outside any window: {'; '.join(f'{t/1000:.1f} {b} {s}' for t, b, s in p['outside']) or '-'}")
        lines.append("trace (cast -> gate):")
        for t in p["trace"]:
            lines.append(f"  {t['t']:6.1f} s {t['bot']:14s} {t['spell']:20s} gate={t['gate']:6s} deadly={t['members_deadly']} "
                         f"le70={t['members_le70']} claim_row={t['claim_row']} since_prev={t['since_prev_s']} expired={t['claim_expired']}")
            tot[f"cast.gate.{t['gate']}"] += 1
        lines.append(f"orders: {json.dumps(p['orders'], sort_keys=True)}")
        lines.append(f"lowest member hp in pull: {p['lowest_pull_pct']}")
        for k, v in p["orders"].items():
            tot[f"order.{k}"] += v
        tot["outside"] += len(p["outside"])
        tot["deaths"] += p["deaths"]
        tot["kills"] += p["result"] == "kill"
        lines.append("")
    lines.append("## totals")
    for k in sorted(tot):
        lines.append(f"  {k}: {tot[k]}")
    return "\n".join(lines), dict(tot)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("db")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--json")
    ap.add_argument("--windows", choices=["auto", "rows", "log"], default="auto")
    a = ap.parse_args()
    pulls = analyse(a.log, a.db, [int(x) for x in a.encounters.split(",")], a.windows)
    text, tot = report(pulls)
    print(text)
    if a.json:
        with open(a.json, "w") as f:
            json.dump({"pulls": pulls, "totals": tot}, f, indent=1)
